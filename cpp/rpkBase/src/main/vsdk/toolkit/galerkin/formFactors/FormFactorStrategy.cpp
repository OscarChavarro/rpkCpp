#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/formFactors/FormFactorClusteredStrategy.h"
#include "vsdk/toolkit/galerkin/formFactors/FormFactorStrategy.h"


/**
References:
- [BEKA1996] Ph. Bekaert, Y. D. Willems, "Error Control for Radiosity", Euro-graphics
  Rendering Workshop, Porto, Portugal, June 1996, pp 153 -164.

- [SILL1995b] F. Sillion, "A Unified Hierarchical Algorithm for Global Illumination
  with Scattering Volumes and Object Clusters", IEEE TVCG Vol 1 Nr 3, September 1995
*/

/**
Tests whether the ray intersects a geometry in the geometrySceneList. Returns
nullptr if the ray hits no geometries. Returns an arbitrary hit
patch if the ray does intersect one or more geometries. Intersections
further away than minimumDistance are ignored.
*/
RpkRayHit *
FormFactorStrategy::shadowTestDiscretization(
    Ray *ray,
    const java::ArrayList<RpkGeometry *> *geometrySceneList,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneQueryWorkspace,
    FormFactorWorkspace *formFactorWorkspace,
    ShadowCache *shadowCache,
    double minimumDistance,
    RpkRayHit *hitStore,
    bool isSceneGeometry,
    bool isClusteredGeometry,
    const RayExclusionSet &exclusions,
    double epsilon)
{
    RenderRayStatistics *shadowStatistics = formFactorWorkspace->getShadowStatistics();
    shadowStatistics->recordShadowRay();
    RpkRayHit *hit = shadowCache->cacheHit(ray, &minimumDistance, hitStore, exclusions, epsilon);
    if ( hit != nullptr ) {
        shadowStatistics->recordShadowCacheHit();
    } else {
        if ( !isClusteredGeometry && !isSceneGeometry ) {
            hit = RpkGeometry::listDiscretizationIntersect(
                geometrySceneList,
                ray,
                epsilon * minimumDistance,
                &minimumDistance,
                RayHitFlag::FRONT | RayHitFlag::ANY,
                hitStore,
                exclusions,
                epsilon);
        } else {
            hit = sceneQuery->intersect(
                ray,
                epsilon * minimumDistance,
                &minimumDistance,
                RayHitFlag::FRONT | RayHitFlag::ANY,
                hitStore,
                exclusions,
                sceneQueryWorkspace);
        }
        if ( hit != nullptr ) {
            shadowCache->addToShadowCache(hit->getPatch());
        }
    }

    return hit;
}

void
FormFactorStrategy::reportNodesTooClose(const GalerkinElement *receiverElement, const GalerkinElement *sourceElement) {
    Logger::reportMessage("FormFactorStrategy", Logger::WARNING, "evaluatePointsPairKernel", java::String::format("Nodes too close too each other (receiver id %d, source id %d)", receiverElement->getId(), sourceElement->getId()));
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
    Matrix2x2 topTransform{};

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
            x[k] = Vector3Dd(static_cast<double>(minX + (*cr)->getU(k) * dx), static_cast<double>(minY + (*cr)->getV(k) * dy), static_cast<double>(minZ + (*cr)->getT(k) * dz));
        }
    } else {
        // What cubature rule should be used over the element
        switch ( element->getPatch()->getNumberOfVertices() ) {
            case 3:
                *cr = role == GalerkinRole::RECEIVER ? galerkinState->getReceiverTriangleCubatureRule() : galerkinState->getSourceTriangleCubatureRule();
                break;
            case 4:
                *cr = role == GalerkinRole::RECEIVER ? galerkinState->getReceiverQuadCubatureRule() : galerkinState->getSourceQuadCubatureRule();
                break;
            default:
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "determineNodes", "Can only handle triangular and quadrilateral patches");
        }

        // Compute the transform relating positions on the element to positions on
        // the patch to which it belongs
        if ( element->getTransformToParent() != nullptr ) {
            element->topTransform(&topTransform);
        }

        // Compute the positions x[k] corresponding to the nodes of the cubature rule
        // in the unit square or triangle used to parametrise the element
        for ( int k = 0; *cr != nullptr && k < (*cr)->getNumberOfNodes(); k++ ) {
            Vector2Dd node;
            node = Vector2Dd(static_cast<double>((*cr)->getU(k)), static_cast<double>((*cr)->getV(k)));
            if ( element->getTransformToParent() != nullptr ) {
                node = topTransform.transformPoint(node);
            }
            element->getPatch()->uniformPoint(node.x, node.y, &x[k]);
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
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneQueryWorkspace,
    FormFactorWorkspace *formFactorWorkspace,
    const Vector3Dd *x,
    const Vector3Dd *y,
    const GalerkinElement *receiverElement,
    const GalerkinElement *sourceElement,
    const java::ArrayList<RpkGeometry *> *shadowGeometryList,
    const bool isSceneGeometry,
    const bool isClusteredGeometry,
    const GalerkinState *galerkinState,
    const RayExclusionSet &exclusions,
    double epsilon)
{
    // Trace the ray from source to receiver (y to x) to handle one-sided surfaces correctly
    Ray ray;
    ray.setOrigin(*y);
    ray.setDirection(x->subtract(*y));
    double distance = ray.getDirection().length();
    ray.setDirection(ray.getDirection().multiplyByInverse(static_cast<double>(distance), epsilon));

    // Don't allow too nearby nodes to interact
    if ( distance < epsilon ) {
        if ( !formFactorWorkspace->deferNodesTooClose(receiverElement, sourceElement) ) {
            reportNodesTooClose(receiverElement, sourceElement);
        }
        return 0.0;
    }

    // Emitter factor times scale, see [SILL1995b]
    double cosThetaY;
    if ( sourceElement->isCluster() ) {
        cosThetaY = 0.25;
    } else {
        cosThetaY = ray.getDirection().dotProduct(sourceElement->getPatch()->getNormal());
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
        cosThetaX = -ray.getDirection().dotProduct(receiverElement->getPatch()->getNormal());
        if ( cosThetaX <= 0.0 ) {
            // Ray hits receiver from the back
            return 0.0;
        }
    }

    // Equation [BEKA1996](1): unoccluded transport kernel (without reflectivity term)
    double formFactorKernelTerm = cosThetaX * cosThetaY / (M_PI * distance * distance);
    double shortenedDistance = static_cast<double>(distance * (1.0 - epsilon));

    // Determine transmissivity (visibility)
    RpkRayHit hitStore;
    double visibilityFactor; // Will be 0.0 or 1.0

    if ( !shadowGeometryList || shadowGeometryList->size() == 0 ) {
        visibilityFactor = 1.0;
    } else if ( !galerkinState->multiResolutionVisibility ) {
        if ( shadowTestDiscretization(
                &ray,
                shadowGeometryList,
                sceneQuery,
                sceneQueryWorkspace,
                formFactorWorkspace,
                shadowCache,
                shortenedDistance,
                &hitStore,
                isSceneGeometry,
                isClusteredGeometry,
                exclusions,
                epsilon) == nullptr ) {
            // No intersection with occluders means no shadow, so full visibility
            visibilityFactor = 1.0;
        } else {
            // If intersection with occluders found, there is shadow, so no visibility
            visibilityFactor = 0.0;
        }
    } else if ( shadowCache->cacheHit(&ray, &shortenedDistance, &hitStore, exclusions, epsilon) ) {
        visibilityFactor = 0.0;
    } else {
        // Case never used if clustering disabled
        double minimumFeatureSize = 2.0
            * static_cast<double>(java::Math::sqrt(galerkinState->getSceneRadiometry()->getTotalArea() * galerkinState->relMinElemArea / M_PI));
        visibilityFactor = FormFactorClusteredStrategy::geomListMultiResolutionVisibility(
            shadowGeometryList, shadowCache, &ray, shortenedDistance, sourceElement->getBlockerSize(), minimumFeatureSize, exclusions, epsilon);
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
    for ( int k = 0; receiverCubatureRule != nullptr && sourceCubatureRule != nullptr && k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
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
    double receiverPhi[GalerkinBasis::MAX_BASIS_SIZE][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]{};

    for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
        if ( receiverElement->isCluster() ) {
            // Constant approximation on clusters
            if ( twoPatchesInteraction->getNumberOfBasisFunctionsOnReceiver() != 1 ) {
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on receiver cluster is not possible");
            }
            receiverPhi[0][k] = 1.0;
        } else {
            for ( int alpha = 0; alpha < twoPatchesInteraction->getNumberOfBasisFunctionsOnReceiver() && receiverBasis != nullptr; alpha++ ) {
                receiverPhi[alpha][k] = receiverBasis->function[alpha](receiverCubatureRule->getU(k), receiverCubatureRule->getV(k));
            }
        }
    }

    // 2. Start with clean deltaRadiance
    double sourcePhi[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]{};

    for ( int i = 0; i < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; i++ ) {
        sourcePhi[i] = 0.0;
    }

    // 3. Compute form factor and write it to interaction K
    for ( int beta = 0; beta < twoPatchesInteraction->getNumberOfBasisFunctionsOnSource(); beta++ ) {
        // Determine basis function values \phi_{j,\beta}(x_l) at sample positions on the source patch
        if ( sourceElement->isCluster() ) {
            if ( beta > 0 ) {
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on source cluster is not possible");
            }
            for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes(); l++ ) {
                sourcePhi[l] = 1.0;
            }
        } else {
            for ( int l = 0; l < sourceCubatureRule->getNumberOfNodes() && sourceBasis != nullptr; l++ ) {
                sourcePhi[l] = sourceBasis->function[beta](sourceCubatureRule->getU(l), sourceCubatureRule->getV(l));
            }
        }

        double gBeta[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]; // G_beta[k] = G_{j,\beta}(x_k)
        double deltaBeta[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]; // delta_beta[k] = \delta_{j,\beta}(x_k)

        for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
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

        for ( int alpha = 0; alpha < twoPatchesInteraction->getNumberOfBasisFunctionsOnReceiver(); alpha++ ) {
            // Compute patch-to-patch form factor for basis function alpha on the
            // receiver and beta on the source
            double gAlphaBeta = 0.0;
            for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
                gAlphaBeta += receiverCubatureRule->getWeight(k) * receiverPhi[alpha][k] * gBeta[k];
            }
            twoPatchesInteraction->getK()[alpha * twoPatchesInteraction->getNumberOfBasisFunctionsOnSource() + beta] = static_cast<double>(receiverElement->getArea() * gAlphaBeta);

            // Second part of error estimate at receiver node x_k
            for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
                deltaBeta[k] += gAlphaBeta * receiverPhi[alpha][k];
            }
        }

        const double source[3] = {sourceRadiance[beta].getR(), sourceRadiance[beta].getG(), sourceRadiance[beta].getB()};
        for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
            const double weight = static_cast<double>(deltaBeta[k]);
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
        link->setDeltaK(static_cast<double>(gMax - gav));
        if ( gav - gMin > link->getDeltaK() ) {
            link->setDeltaK(static_cast<double>(gav - gMin));
        }
    } else {
        link->setDeltaK(0.0);
        for ( int k = 0; k < receiverCubatureRule->getNumberOfNodes(); k++ ) {
            const ColorRgb difference(deltaRadiance[k][0], deltaRadiance[k][1], deltaRadiance[k][2]);
            const ColorRgb relativeError = difference.divide(sourceRadiance[0]);
            double delta = java::Math::abs(relativeError.maximumComponent());
            if ( delta > link->getDeltaK() ) {
                link->setDeltaK(static_cast<double>(delta));
            }
        }
    }
    link->setNumberOfReceiverCubaturePositions(1); // One error estimation coefficient
}

/**
Higher order area to area form factor computation. See [BEKA1996].
*/
void
FormFactorStrategy::doHigherOrderAreaToAreaFormFactor(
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
        receiverBasis = nullptr;
    } else {
        receiverBasis = GalerkinBasis::basisForVertexCount(receiverElement->getPatch()->getNumberOfVertices());
    }

    if ( sourceElement->isCluster() ) {
        sourceBasis = nullptr;
    } else {
        sourceBasis = GalerkinBasis::basisForVertexCount(sourceElement->getPatch()->getNumberOfVertices());
    }

    // 2. Compute form factor (sets K)
    const ColorRgb *sourceRadiance = (galerkinState->galerkinIterationMethod == SOUTH_WELL) ?
         sourceElement->getUnShotRadiance() : sourceElement->getRadiance();
    double deltaRadiance[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][3]{}; // See Bekaert & Willems, p159 bottom
    double gMin = Numeric::HUGE_DOUBLE_VALUE;
    double gMax = -Numeric::HUGE_DOUBLE_VALUE;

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
   hierarchicRefinementEvaluateInteraction)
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
FormFactorStrategy::computeAreaToAreaFormFactorVisibility(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneQueryWorkspace,
    FormFactorWorkspace *formFactorWorkspace,
    const java::ArrayList<RpkGeometry *> *geometryShadowList,
    const bool isSceneGeometry,
    const bool isClusteredGeometry,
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
            if ( link->getNumberOfBasisFunctionsOnReceiver() == 1 && link->getNumberOfBasisFunctionsOnSource() == 1 ) {
                link->getK()[0] = 0.0;
            } else {
                for ( int i = 0;
                      i < link->getNumberOfBasisFunctionsOnReceiver() * link->getNumberOfBasisFunctionsOnSource();
                      i++ ) {
                    link->getK()[i] = 0.0;
                }
            }

            // And a large error on the form factor
            link->setDeltaK(1.0);
            link->setNumberOfReceiverCubaturePositions(1);

            // And half visibility
            link->setVisibility(128);
            return;
        }
    } else {
        // We assume that no light transport can take place between a surface element
        // and itself. It would cause trouble if we would go on b.t.w.
        if ( receiverElement == sourceElement ) {
            // Take 0. as form factor
            if ( link->getNumberOfBasisFunctionsOnReceiver() == 1 && link->getNumberOfBasisFunctionsOnSource() == 1 ) {
                link->getK()[0] = 0.0;
            } else {
                for ( int i = 0;
                      i < link->getNumberOfBasisFunctionsOnReceiver() * link->getNumberOfBasisFunctionsOnSource();
                      i++ ) {
                    link->getK()[i] = 0.0;
                }
            }

            // And a 0 error on the form factor
            link->setDeltaK(0.0);
            link->setNumberOfReceiverCubaturePositions(1);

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
    const bool sameReceiver = receiverElement == formFactorWorkspace->getLastReceiver();
    const bool sameSource = sourceElement == formFactorWorkspace->getLastSource();

    if ( !sameReceiver ) {
        const CubatureRule *rule = formFactorWorkspace->getReceiverCubatureRule();
        determineNodes(receiverElement, GalerkinRole::RECEIVER, galerkinState, &rule, x);
        formFactorWorkspace->setReceiverCubatureRule(rule);
    }

    // Same for the source element
    if ( !sameSource ) {
        const CubatureRule *rule = formFactorWorkspace->getSourceCubatureRule();
        determineNodes(sourceElement, GalerkinRole::SOURCE, galerkinState, &rule, y);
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

        // Exclude the patches in order to avoid immediate self-intersections
        const RpkGeometry *receiverGeometry = receiverElement->isCluster() ? receiverElement->getGeometry() : nullptr;
        const RpkGeometry *sourceGeometry = sourceElement->isCluster() ? sourceElement->getGeometry() : nullptr;
        const RayExclusionSet exclusions(
            receiverElement->isCluster() ? nullptr : receiverElement->getPatch(),
            receiverElement->isCluster() ? nullptr : receiverElement->getPatch()->getTwin(),
            sourceElement->isCluster() ? nullptr : sourceElement->getPatch(),
            sourceElement->isCluster() ? nullptr : sourceElement->getPatch()->getTwin(),
            receiverGeometry,
            receiverGeometry != nullptr ? receiverGeometry->getFirstFaceIndex() : 0,
            receiverGeometry != nullptr ? receiverGeometry->getLastFaceIndex() : -1,
            sourceGeometry,
            sourceGeometry != nullptr ? sourceGeometry->getFirstFaceIndex() : 0,
            sourceGeometry != nullptr ? sourceGeometry->getLastFaceIndex() : -1);


        double maximumKernelValue = 0.0; // Compute maximum un-occluded kernel value
        unsigned visibilityCount = 0; // Count the number of rays that "pass" occluders
        for ( int r = 0; receiveCubatureRule != nullptr && r < receiveCubatureRule->getNumberOfNodes(); r++ ) {
            for ( int s = 0; sourceCubatureRule != nullptr && s < sourceCubatureRule->getNumberOfNodes(); s++ ) {
                Gxy[r][s] = evaluatePointsPairKernel(
                    &shadowCache,
                    sceneQuery,
                    sceneQueryWorkspace,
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
                if ( java::Math::abs(Gxy[r][s]) > epsilon ) {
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
        if ( link->getNumberOfBasisFunctionsOnReceiver() == 1 && link->getNumberOfBasisFunctionsOnSource() == 1 ) {
            // Constant (1) basis functions is used on clusters
            FormFactorClusteredStrategy::doConstantAreaToAreaFormFactor(link, receiveCubatureRule, sourceCubatureRule, Gxy);
        } else {
            // So far only linear (3) basis functions being used. Quadratic and cubic not being selected
            doHigherOrderAreaToAreaFormFactor(link, receiveCubatureRule, sourceCubatureRule, Gxy, galerkinState);
        }
    }

    // Remember receiver and source for next time
    formFactorWorkspace->setLastPair(receiverElement, sourceElement);

    if ( galerkinState->clusteringStrategy == GalerkinClusteringStrategy::ISOTROPIC
        && (receiverElement->isCluster() || sourceElement->isCluster()) ) {
        link->setDeltaK(static_cast<double>(maximumKernelValue * sourceElement->getArea()));
    }

    // Returns the visibility: basically the fraction of rays that did not hit an occluder
    if ( sourceCubatureRule != nullptr && receiveCubatureRule != nullptr ) {
        link->setVisibility(static_cast<unsigned char>(static_cast<unsigned>(255.0 * static_cast<double>(visibilityCount) /
            static_cast<double>(receiveCubatureRule->getNumberOfNodes() * sourceCubatureRule->getNumberOfNodes()))));
    }

    if ( galerkinState->exactVisibility && geometryShadowList != nullptr && link->getVisibility() == 255 ) {
        // Not full visibility, we missed the shadow!
        link->setVisibility(254);
    }
}
