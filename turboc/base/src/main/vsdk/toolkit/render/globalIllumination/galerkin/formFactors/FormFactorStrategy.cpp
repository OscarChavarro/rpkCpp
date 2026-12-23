#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"

const double FormFactorStrategy::KERNEL_BOUND_START = 1e30;


/**
References:
- [BEKA1996] Ph. Bekaert, Y. D. Willems, "Error Control for Radiosity", Euro-graphics
  Rendering Workshop, Porto, Portugal, June 1996, pp 153 -164.

- [SILL1995b] F. Sillion, "A Unified Hierarchical Algorithm for Global Illumination
  with Scattering Volumes and Object Clusters", IEEE TVCG Vol 1 Nr 3, September 1995
*/

/**
Tests whether the ray intersects a candidate occluder (or, for the world
lists, the scene). Returns -1 if the ray hits nothing. Returns an arbitrary hit
patch if the ray does intersect one or more geometries. Intersections
further away than minimumDistance are ignored.
*/
int
FormFactorStrategy::shadowTestDiscretization(
    Ray *ray,
    const GalerkinCandidateList *candidates,
    GalerkinVisibilityWorkspace *visibilityWorkspace,
    FormFactorWorkspace *formFactorWorkspace,
    ShadowCache *shadowCache,
    double minimumDistance,
    BOOLEAN isSceneGeometry,
    BOOLEAN isClusteredGeometry,
    const GalerkinState *galerkinState,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    RenderRayStatistics *shadowStatistics = formFactorWorkspace->getShadowStatistics();
    shadowStatistics->recordShadowRay();
    const GalerkinFaceTable &faces = *galerkinState->getFaces();
    int hit = shadowCache->cacheHit(faces, ray, &minimumDistance, exclusions, epsilon);
    if ( hit >= 0 ) {
        shadowStatistics->recordShadowCacheHit();
    } else {
        if ( !isClusteredGeometry && !isSceneGeometry ) {
            hit = GalerkinOccluderTest::candidatesFirstHit(
                faces,
                *galerkinState->getGeometries(),
                candidates,
                ray,
                epsilon * minimumDistance,
                &minimumDistance,
                exclusions,
                epsilon);
        } else {
            hit = galerkinState->getVisibility()->anyFrontFaceHit(
                ray,
                epsilon * minimumDistance,
                &minimumDistance,
                exclusions,
                visibilityWorkspace);
        }
        if ( hit >= 0 ) {
            shadowCache->addToShadowCache(hit);
        }
    }

    return hit;
}

void
FormFactorStrategy::reportNodesTooClose(const GalerkinElement *receiverElement, const GalerkinElement *sourceElement) {
    Logger::reportMessage("FormFactorStrategy", Logger::WARNING, "evaluatePointsPairKernel", String("Nodes too close too each other (receiver id ") + String::valueOf(receiverElement->getId()) + ", source id " + String::valueOf(sourceElement->getId()) + ")");
}

/**
This routine determines the cubature rule to be used on the given element
and computes the positions on the elements patch that correspond to the nodes
of the cubature rule on the element. The role (RECEIVER or SOURCE) is only
relevant for surface elements
*/
void
FormFactorStrategy::determineNodes(
        const GalerkinElement *element,
        const GalerkinRole role,
        const GalerkinState *galerkinState,
        const CubatureRule **cr,
        Vector3Dd x[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    Matrix2x2 topTransform;

    if ( element->isCluster() ) {
        *cr = galerkinState->getClusterRule();

        AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox::empty();
        element->bounds(&boundingBox);

        double dx = boundingBox.extent(0);
        double dy = boundingBox.extent(1);
        double dz = boundingBox.extent(2);

        const double minX = boundingBox.getMin().x();
        const double minY = boundingBox.getMin().y();
        const double minZ = boundingBox.getMin().z();

        for ( int k = 0; k < (*cr)->getNumberOfNodes(); k++ ) {
            x[k] = Vector3Dd(((double)(minX + (*cr)->getU(k) * dx)), ((double)(minY + (*cr)->getV(k) * dy)), ((double)(minZ + (*cr)->getT(k) * dz)));
        }
    } else {
        // What cubature rule should be used over the element
        switch ( element->getFace().getNumberOfVertices() ) {
            case 3:
                *cr = role == RECEIVER ? galerkinState->getReceiverTriangleCubatureRule() : galerkinState->getSourceTriangleCubatureRule();
                break;
            case 4:
                *cr = role == RECEIVER ? galerkinState->getReceiverQuadCubatureRule() : galerkinState->getSourceQuadCubatureRule();
                break;
            default:
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "determineNodes", "Can only handle triangular and quadrilateral patches");
        }

        // Compute the transform relating positions on the element to positions on
        // the patch to which it belongs
        if ( element->getTransformToParent() != NULL ) {
            element->topTransform(&topTransform);
        }

        // Compute the positions x[k] corresponding to the nodes of the cubature rule
        // in the unit square or triangle used to parametrise the element
        for ( int k = 0; *cr != NULL && k < (*cr)->getNumberOfNodes(); k++ ) {
            Vector2Dd node;
            node = Vector2Dd(((double)((*cr)->getU(k))), ((double)((*cr)->getV(k))));
            if ( element->getTransformToParent() != NULL ) {
                node = topTransform.transformPoint(node);
            }
            x[k] = element->getFace().uniformPointAt(node.x, node.y);
        }
    }
}

/**
Evaluates the radiosity kernel (*not* taking into account the reflectivity of
the receiver) at positions x on the receiverElement and y on
sourceElement. The shadowGeometryList contains potential occluders.
Shadow caching is used to speed up the visibility detection
between x and y. The shadow cache is initialized before doing the first
evaluation of the kernel between each pair of patches. The un-occluded
point-to-point form factor is returned. Visibility is computed and returned
as part of the kernel.
*/
double
FormFactorStrategy::evaluatePointsPairKernel(
    ShadowCache *shadowCache,
    GalerkinVisibilityWorkspace *visibilityWorkspace,
    FormFactorWorkspace *formFactorWorkspace,
    const Vector3Dd *x,
    const Vector3Dd *y,
    const GalerkinElement *receiverElement,
    const GalerkinElement *sourceElement,
    const GalerkinCandidateList *shadowGeometryList,
    const BOOLEAN isSceneGeometry,
    const BOOLEAN isClusteredGeometry,
    const GalerkinState *galerkinState,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    // Trace the ray from source to receiver (y to x) to handle one-sided surfaces correctly
    Ray ray;
    ray.setOrigin(*y);
    ray.setDirection(x->subtract(*y));
    double distance = ray.getDirection().length();
    ray.setDirection(ray.getDirection().multiplyByInverse(((double)(distance)), epsilon));

    // Don't allow too nearby nodes to interact
    if ( distance < epsilon ) {
        reportNodesTooClose(receiverElement, sourceElement);
        return 0.0;
    }

    // Emitter factor times scale, see [SILL1995b]
    double cosThetaY;
    if ( sourceElement->isCluster() ) {
        cosThetaY = 0.25;
    } else {
        cosThetaY = ray.getDirection().dotProduct(sourceElement->getFace().getNormal());
        if ( cosThetaY <= 0.0 ) {
            // Ray leaves behind the source
            return 0.0;
        }
    }

    // Receiver factor times scale
    double cosThetaX;
    if ( receiverElement->isCluster() ) {
        cosThetaX = 0.25;
    } else {
        cosThetaX = -ray.getDirection().dotProduct(receiverElement->getFace().getNormal());
        if ( cosThetaX <= 0.0 ) {
            // Ray hits receiver from the back
            return 0.0;
        }
    }

    // Equation [BEKA1996](1): unoccluded transport kernel (without reflectivity term)
    double formFactorKernelTerm = cosThetaX * cosThetaY / (M_PI * distance * distance);
    double shortenedDistance = ((double)(distance * (1.0 - epsilon)));

    // Determine transmissivity (visibility)
    double visibilityFactor; // Will be 0.0 or 1.0

    if ( !shadowGeometryList || shadowGeometryList->size() == 0 ) {
        visibilityFactor = 1.0;
    } else if ( !galerkinState->multiResolutionVisibility ) {
        if ( shadowTestDiscretization(
                &ray,
                shadowGeometryList,
                visibilityWorkspace,
                formFactorWorkspace,
                shadowCache,
                shortenedDistance,
                isSceneGeometry,
                isClusteredGeometry,
                galerkinState,
                exclusions,
                epsilon) < 0 ) {
            // No intersection with occluders means no shadow, so full visibility
            visibilityFactor = 1.0;
        } else {
            // If intersection with occluders found, there is shadow, so no visibility
            visibilityFactor = 0.0;
        }
    } else if ( shadowCache->cacheHit(*galerkinState->getFaces(), &ray, &shortenedDistance, exclusions, epsilon) >= 0 ) {
        visibilityFactor = 0.0;
    } else {
        // Case never used if clustering disabled
        double minimumFeatureSize = 2.0
            * ((double)(Math::sqrt(galerkinState->getRadiometry().getTotalArea() * galerkinState->relMinElemArea / M_PI)));
        visibilityFactor = FormFactorClusteredStrategy::geomListMultiResVis(
            shadowGeometryList, shadowCache, &ray, shortenedDistance, sourceElement->getBlockerSize(), minimumFeatureSize, galerkinState, exclusions, epsilon);
    }

    return formFactorKernelTerm * visibilityFactor;
}

/**
Bounds the point-to-area form factor at every receiver node by 1. The form
factor from a point x_k to the source, G(x_k) = A_s sum_l w_l G(x_k, y_l), is
the fraction of the hemisphere over x_k that the source covers, so it never
exceeds 1: summed over all sources it is at most 1, the bound [BEKA1996]
section 4.1 states after its equation (11). The cubature estimate is the
imprecise numerical integration of [BEKA1996] section 7, and it exceeds it when
nodes of two elements nearly touch (elements meeting at an edge or a corner),
where 1 / (pi r^2) explodes. With elements already at the minimum area the
refinement cannot remove such a link, and a link with G > 1 and its reciprocal
form a feedback loop of gain above 1 that makes the solution diverge (a tiny
element turns into a bright emitter). The kernel values of a receiver node
whose estimate exceeds 1 are scaled by the same factor, so that the node's
estimate is 1 and its shape over the source (the higher order coefficients
and the error estimate) is kept. Legitimate estimates are below 1 and stay
untouched. With nodes on cluster bounding boxes (0.25 cosine terms) the same
bound holds
*/
void
FormFactorStrategy::boundPointToAreaFormFactors(
    const CubatureRule *receiverCubatureRule,
    const CubatureRule *sourceCubatureRule,
    const double sourceArea,
    double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    for ( int k = 0; receiverCubatureRule != NULL && sourceCubatureRule != NULL && k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
        double g = 0.0;
        for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes(); l++ ) {
            g += sourceCubatureRule->getWeight(l) * Gxy[k][l];
        }
        g *= sourceArea;
        if ( g > 1.0 ) {
            const double scale = 1.0 / g;
            for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes(); l++ ) {
                Gxy[k][l] *= scale;
            }
        }
    }
}

inline void
FormFactorStrategy::computeInteractionFormFactor(
    const CubatureRule *receiverCubatureRule,
    const CubatureRule *sourceCubatureRule,
    const double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
    const GalerkinElement *sourceElement,
    const GalerkinElement *receiverElement,
    const GalerkinBasis *sourceBasis,
    const GalerkinBasis *receiverBasis,
    const ColorRgb *sourceRadiance,
    double *gMin,
    double *gMax,
    double deltaRadiance[][3],
    Interaction *twoPatchesInteraction)
{
    // 1. Determine basis function values \phi_{i,\alpha}(x_k) at sample positions on the
    //    receiver patch for all basis functions \alpha
    double receiverPhi[GalerkinBasis::MAX_BASIS_SIZE][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES] = { { 0.0 } };

    for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
        if ( receiverElement->isCluster() ) {
            // Constant approximation on clusters
            if ( twoPatchesInteraction->getNumOBasisFnctnORecv() != 1 ) {
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "dHighOrdAreaTAreaFormFactor", "non-constant approximation on receiver cluster is not possible");
            }
            receiverPhi[0][k] = 1.0;
        } else {
            for ( int alpha = 0; alpha < twoPatchesInteraction->getNumOBasisFnctnORecv() && receiverBasis != NULL; alpha++ ) {
                receiverPhi[alpha][k] = receiverBasis->function[alpha](receiverCubatureRule->getU(k), receiverCubatureRule->getV(k));
            }
        }
    }

    // 2. Start with clean deltaRadiance
    double sourcePhi[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES] = { 0.0 };

    for ( int i = 0; i < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; i++ ) {
        sourcePhi[i] = 0.0;
    }

    // 3. Compute form factor and write it to interaction K
    for ( int beta = 0; beta < twoPatchesInteraction->getNumOBasisFnctnOSrc(); beta++ ) {
        // Determine basis function values \phi_{j,\beta}(x_l) at sample positions on the source patch
        if ( sourceElement->isCluster() ) {
            if ( beta > 0 ) {
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "dHighOrdAreaTAreaFormFactor", "non-constant approximation on source cluster is not possible");
            }
            for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes(); l++ ) {
                sourcePhi[l] = 1.0;
            }
        } else {
            for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes() && sourceBasis != NULL; l++ ) {
                sourcePhi[l] = sourceBasis->function[beta](sourceCubatureRule->getU(l), sourceCubatureRule->getV(l));
            }
        }

        double gBeta[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]; // G_beta[k] = G_{j,\beta}(x_k)
        double deltaBeta[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]; // delta_beta[k] = \delta_{j,\beta}(x_k)

        int k;
        for ( k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
            // Compute point-to-patch form factors for positions x_k on receiver and
            // basis function \beta on the source
            gBeta[k] = 0.0;
            for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes(); l++ ) {
                gBeta[k] += sourceCubatureRule->getWeight(l) * Gxy[k][l] * sourcePhi[l];
            }
            gBeta[k] *= sourceElement->getArea();

            // First part of error estimate at receiver node x_k
            deltaBeta[k] = -gBeta[k];
        }

        for ( int alpha = 0; alpha < twoPatchesInteraction->getNumOBasisFnctnORecv(); alpha++ ) {
            // Compute patch-to-patch form factor for basis function alpha on the
            // receiver and beta on the source
            double gAlphaBeta = 0.0;
            int k;
            for ( k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
                gAlphaBeta += receiverCubatureRule->getWeight(k) * receiverPhi[alpha][k] * gBeta[k];
            }
            twoPatchesInteraction->getK()[alpha * twoPatchesInteraction->getNumOBasisFnctnOSrc() + beta] = ((double)(receiverElement->getArea() * gAlphaBeta));

            // Second part of error estimate at receiver node x_k
            for ( k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
                deltaBeta[k] += gAlphaBeta * receiverPhi[alpha][k];
            }
        }

        const double source[3] = {sourceRadiance[beta].getR(), sourceRadiance[beta].getG(), sourceRadiance[beta].getB()};
        for ( k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
            const double weight = ((double)(deltaBeta[k]));
            for ( int channel = 0; channel < 3; channel++ ) {
                deltaRadiance[k][channel] += weight * source[channel];
            }
        }

        if ( beta == 0 ) {
            // Determine minimum and maximum point-to-patch form factor
            for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
                if ( gBeta[k] < *gMin ) {
                    *gMin = gBeta[k];
                }
                if ( gBeta[k] > *gMax ) {
                    *gMax = gBeta[k];
                }
            }
        }
    }
}

inline void
FormFactorStrategy::computeInteractionError(
    const CubatureRule *receiverCubatureRule,
    const GalerkinElement *receiverElement,
    const double gMin,
    const double gMax,
    const ColorRgb *sourceRadiance,
    double deltaRadiance[][3],
    Interaction *link)
{
    // Compute error and write it to interaction deltaK
    if ( sourceRadiance[0].isBlack() ) {
        // No source radiance: use constant radiance error approximation
        double gav = link->getK()[0] / receiverElement->getArea();
        link->setDeltaK(((double)(gMax - gav)));
        if ( gav - gMin > link->getDeltaK() ) {
            link->setDeltaK(((double)(gav - gMin)));
        }
    } else {
        link->setDeltaK(0.0);
        for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
            const ColorRgb difference(deltaRadiance[k][0], deltaRadiance[k][1], deltaRadiance[k][2]);
            const ColorRgb relativeError = difference.divide(sourceRadiance[0]);
            double delta = Math::abs(relativeError.maximumComponent());
            if ( delta > link->getDeltaK() ) {
                link->setDeltaK(((double)(delta)));
            }
        }
    }
    link->setNumORecvCbtrPstns(1); // One error estimation coefficient
}

/**
Higher order area to area form factor computation. See [BEKA1996].
*/
void
FormFactorStrategy::dHighOrdAreaTAreaFormFactor(
    Interaction *twoPatchesInteraction,
    const CubatureRule *receiverCubatureRule,
    const CubatureRule *sourceCubatureRule,
    const double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
    const GalerkinState *galerkinState)
{
    // 1. Receiver and source basis description
    const GalerkinElement *receiverElement = twoPatchesInteraction->getReceiverElement();
    const GalerkinElement *sourceElement = twoPatchesInteraction->getSourceElement();
    const GalerkinBasis *receiverBasis;
    const GalerkinBasis *sourceBasis;

    if ( receiverElement->isCluster() ) {
        // No basis description for clusters: we always use a constant approximation on clusters
        receiverBasis = NULL;
    } else {
        receiverBasis = GalerkinBasis::basisForVertexCount(receiverElement->getFace().getNumberOfVertices());
    }

    if ( sourceElement->isCluster() ) {
        sourceBasis = NULL;
    } else {
        sourceBasis = GalerkinBasis::basisForVertexCount(sourceElement->getFace().getNumberOfVertices());
    }

    // 2. Compute form factor (sets K)
    const ColorRgb *sourceRadiance = (galerkinState->galerkinIterationMethod == SOUTH_WELL) ?
         sourceElement->getUnShotRadiance() : sourceElement->getRadiance();
    double deltaRadiance[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][3] = { { 0.0 } }; // See Bekaert & Willems, p159 bottom
    double gMin = KERNEL_BOUND_START;
    double gMax = -KERNEL_BOUND_START;

    computeInteractionFormFactor(
        receiverCubatureRule,
        sourceCubatureRule,
        Gxy,
        sourceElement,
        receiverElement,
        sourceBasis,
        receiverBasis,
        sourceRadiance,
        &gMin,
        &gMax,
        deltaRadiance,
        twoPatchesInteraction);

    // 3. Compute error (sets deltaK)
    computeInteractionError(
        receiverCubatureRule, // Inputs
        receiverElement,
        gMin,
        gMax,
        sourceRadiance,
        deltaRadiance,
        twoPatchesInteraction);
}

/**
Area (or volume) to area (or volume) form factor:

IN:
  - link->receiverElement
  - link->sourceElement
  - link->numberOfBasisFunctionsOnReceiver
  - link->numberOfBasisFunctionsOnSource: receiver and source element
    and the number of basis functions to consider on them.
  - geometryShadowList: a list of possible occluders

OUT:
 - link->K: generalized form factor / form factors
 - link->deltaK: error estimation coefficients (to be used in the refinement oracle
   hierRefEvalInter)
 - link->numberOfReceiverCubaturePositions: number of error estimation coefficients (only 1 for the moment)
 - link->visibility: visibility factor from 0 (totally occluded) to 255 (total visibility)

Assumptions:
- The first basis function on the elements is constant and equal to 1
- The basis functions are orthonormal on their reference domain (unit square or standard triangle)
- The parameter mapping on the elements is uniform
- The cubature rules defined for triangles, quads and boxes provides sample points in 2D (z = 0) or 3D,
  allowing area to area, area to volume and volume to volume computations

With these assumptions, the jacobians are all constant and equal to the area
of the elements and the basis overlap matrices are the area of the element times
the unit matrix, see [BEKA1996].

We always use a constant approximation on clusters. For the form factor
computations, a cluster area of one fourth of it's total surface area
is used, see [SILL1995b].
*/
void
FormFactorStrategy::cmptAreaTAreaFormFactorVis(
    GalerkinVisibilityWorkspace *visibilityWorkspace,
    FormFactorWorkspace *formFactorWorkspace,
    const GalerkinCandidateList *geometryShadowList,
    const BOOLEAN isSceneGeometry,
    const BOOLEAN isClusteredGeometry,
    Interaction *link,
    const GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *receiverElement = link->getReceiverElement();
    GalerkinElement *sourceElement = link->getSourceElement();

    if ( receiverElement->isCluster() || sourceElement->isCluster() ) {
        AxisAlignedBoundingBox sourceBoundingBox = AxisAlignedBoundingBox::empty();
        AxisAlignedBoundingBox receiverBoundingBox = AxisAlignedBoundingBox::empty();
        receiverElement->bounds(&receiverBoundingBox);
        sourceElement->bounds(&sourceBoundingBox);

        // Do not allow interactions between a pair of overlapping source and receiver
        if ( !receiverBoundingBox.isDisjointFrom(sourceBoundingBox) ) {
            // Take 0 as form factor
            if ( link->getNumOBasisFnctnORecv() == 1 && link->getNumOBasisFnctnOSrc() == 1 ) {
                link->getK()[0] = 0.0;
            } else {
                for ( int i = 0;
                      i < link->getNumOBasisFnctnORecv() * link->getNumOBasisFnctnOSrc();
                      i++ ) {
                    link->getK()[i] = 0.0;
                }
            }

            // And a large error on the form factor
            link->setDeltaK(1.0);
            link->setNumORecvCbtrPstns(1);

            // And half visibility
            link->setVisibility(128);
            return;
        }
    } else {
        // We assume that no light transport can take place between a surface element
        // and itself. It would cause trouble if we would go on b.t.w.
        if ( receiverElement == sourceElement ) {
            // Take 0. as form factor
            if ( link->getNumOBasisFnctnORecv() == 1 && link->getNumOBasisFnctnOSrc() == 1 ) {
                link->getK()[0] = 0.0;
            } else {
                for ( int i = 0;
                      i < link->getNumOBasisFnctnORecv() * link->getNumOBasisFnctnOSrc();
                      i++ ) {
                    link->getK()[i] = 0.0;
                }
            }

            // And a 0 error on the form factor
            link->setDeltaK(0.0);
            link->setNumORecvCbtrPstns(1);

            // And full occlusion
            link->setVisibility(0);
            return;
        }
    }

    // If the receiver is another one than before, determine the cubature
    // rule to be used on it and the nodes (positions on the patch)
    // Very often, the source or receiver element is the same as the one in
    // the previous call of the function. The cubature rules, nodes and kernel
    // values of the last pair are kept in the form factor workspace
    Vector3Dd *x = formFactorWorkspace->getReceiverNodes();
    Vector3Dd *y = formFactorWorkspace->getSourceNodes();
    double (*Gxy)[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES] = formFactorWorkspace->getKernel();
    const BOOLEAN sameReceiver = receiverElement == formFactorWorkspace->getLastReceiver();
    const BOOLEAN sameSource = sourceElement == formFactorWorkspace->getLastSource();

    if ( !sameReceiver ) {
        const CubatureRule *rule = formFactorWorkspace->getReceiverCubatureRule();
        determineNodes(receiverElement, RECEIVER, galerkinState, &rule, x);
        formFactorWorkspace->setReceiverCubatureRule(rule);
    }

    // Same for the source element
    if ( !sameSource ) {
        const CubatureRule *rule = formFactorWorkspace->getSourceCubatureRule();
        determineNodes(sourceElement, SOURCE, galerkinState, &rule, y);
        formFactorWorkspace->setSourceCubatureRule(rule);
    }
    const CubatureRule *receiveCubatureRule = formFactorWorkspace->getReceiverCubatureRule();
    const CubatureRule *sourceCubatureRule = formFactorWorkspace->getSourceCubatureRule();

    // Evaluate the radiosity kernel between each pair of nodes on the source
    // and the receiver element if at least receiver or source changed since
    // last time
    if ( !sameReceiver || !sameSource ) {
        // Use shadow caching for accelerating occlusion detection
        ShadowCache shadowCache;

        // Exclude the faces (and their twins) in order to avoid immediate
        // self-intersections, and the faces below a cluster
        const GalerkinFaceTable *faces = galerkinState->getFaces();
        const GalerkinGeometryTable *geometries = galerkinState->getGeometries();
        const int receiverFace = receiverElement->isCluster() ? -1 : receiverElement->getFaceIndex();
        const int sourceFace = sourceElement->isCluster() ? -1 : sourceElement->getFaceIndex();
        const int receiverTwin = receiverFace >= 0 ? faces->getTwin(receiverFace) : -1;
        const int sourceTwin = sourceFace >= 0 ? faces->getTwin(sourceFace) : -1;
        const int receiverNode = receiverElement->isCluster() ? receiverElement->getNode() : -1;
        const int sourceNode = sourceElement->isCluster() ? sourceElement->getNode() : -1;
        const int receiverFirstFace = receiverNode >= 0 ? geometries->getFirstFace(receiverNode) : 0;
        const int receiverLastFace = receiverNode >= 0 ? geometries->getLastFace(receiverNode) : -1;
        const int sourceFirstFace = sourceNode >= 0 ? geometries->getFirstFace(sourceNode) : 0;
        const int sourceLastFace = sourceNode >= 0 ? geometries->getLastFace(sourceNode) : -1;
        const GalerkinRayExclusions exclusions(
            receiverFace,
            receiverTwin,
            sourceFace,
            sourceTwin,
            receiverNode,
            receiverFirstFace,
            receiverLastFace,
            sourceNode,
            sourceFirstFace,
            sourceLastFace);


        double maximumKernelValue = 0.0; // Compute maximum un-occluded kernel value
        unsigned visibilityCount = 0; // Count the number of rays that "pass" occluders
        for ( int r = 0; receiveCubatureRule != NULL && r < receiveCubatureRule->getNumberOfNodes(); r++ ) {
            for ( int s = 0; sourceCubatureRule != NULL && s < sourceCubatureRule->getNumberOfNodes(); s++ ) {
                Gxy[r][s] = evaluatePointsPairKernel(
                    &shadowCache,
                    visibilityWorkspace,
                    formFactorWorkspace,
                    &x[r],
                    &y[s],
                    receiverElement,
                    sourceElement,
                    geometryShadowList,
                    isSceneGeometry,
                    isClusteredGeometry,
                    galerkinState,
                    exclusions,
                    epsilon);

                if ( Gxy[r][s] > maximumKernelValue ) {
                    maximumKernelValue = Gxy[r][s];
                }
                if ( Math::abs(Gxy[r][s]) > epsilon ) {
                    visibilityCount++;
                }
            }
        }

        formFactorWorkspace->setMaximumKernelValue(maximumKernelValue);
        formFactorWorkspace->setVisibilityCount(visibilityCount);
        boundPointToAreaFormFactors(receiveCubatureRule, sourceCubatureRule, sourceElement->getArea(), Gxy);
    }

    const double maximumKernelValue = formFactorWorkspace->getMaximumKernelValue();
    const unsigned visibilityCount = formFactorWorkspace->getVisibilityCount();

    if ( visibilityCount != 0 ) {
        // Actually compute the form factors
        if ( link->getNumOBasisFnctnORecv() == 1 && link->getNumOBasisFnctnOSrc() == 1 ) {
            // Constant (1) basis functions is used on clusters
            FormFactorClusteredStrategy::doConstantAreaToAreaFormFactor(link, receiveCubatureRule, sourceCubatureRule, Gxy);
        } else {
            // So far only linear (3) basis functions being used. Quadratic and cubic not being selected
            dHighOrdAreaTAreaFormFactor(link, receiveCubatureRule, sourceCubatureRule, Gxy, galerkinState);
        }
    }

    // Remember receiver and source for next time
    formFactorWorkspace->setLastPair(receiverElement, sourceElement);

    if ( galerkinState->clusteringStrategy == ISOTROPIC
        && (receiverElement->isCluster() || sourceElement->isCluster()) ) {
        link->setDeltaK(((double)(maximumKernelValue * sourceElement->getArea())));
    }

    // Returns the visibility: basically the fraction of rays that did not hit an occluder
    if ( sourceCubatureRule != NULL && receiveCubatureRule != NULL ) {
        link->setVisibility(((unsigned char)(((unsigned)(255.0 * ((double)(visibilityCount)) /
            ((double)(receiveCubatureRule->getNumberOfNodes() * sourceCubatureRule->getNumberOfNodes())))))));
    }

    if ( galerkinState->exactVisibility && geometryShadowList != NULL && link->getVisibility() == 255 ) {
        // Not full visibility, we missed the shadow!
        link->setVisibility(254);
    }
}
