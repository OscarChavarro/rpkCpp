/**
Hierarchical refinement
*/

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/Shaft.h"

void
HierarchicalRefinementStrategy::prepareRefinementIterationState(GalerkinState *galerkinStateRef) {
    const GalerkinRadiometry &radiometry = galerkinStateRef->getRadiometry();
    galerkinStateRef->setRefinementMinimumArea(radiometry.getTotalArea() * galerkinStateRef->getRelMinElemArea());
    galerkinStateRef->setRefRadianceErrorThreshold(hierRefClrTErrr(radiometry.getMaxSelfEmittedRadiance())
        * galerkinStateRef->getRelLinkErrorThreshold());
    galerkinStateRef->setRefPowerErrorThresholdNumerator(hierRefClrTErrr(radiometry.getMaxSelfEmittedPower())
        * galerkinStateRef->getRelLinkErrorThreshold());
    galerkinStateRef->setRefinementMaxDirectPotential(galerkinStateRef->getDirectPotentials()->getMaximumPotential());
}

/**
Does shaft-culling between elements in a interaction (if the user asked for it).
Updates the *candidatesList. Returns the old candidate list, so it can be restored
later (using hierarchicRefinementUnCull())
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementCull(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    BOOLEAN isClusteredGeometry,
    const GalerkinState *galerkinStateRef,
    double epsilon)
{
    if ( *candidatesListRef == NULL ) {
        return;
    }

    if ( galerkinStateRef->getShaftCullMode() == DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinStateRef->getShaftCullMode() == ALWAYS_DO_SHAFT_CULLING ) {
        Shaft shaft(galerkinStateRef->getFaces(), galerkinStateRef->getGeometries());
        // Keep these temporaries alive during the full culling pass because Shaft
        // stores references used later in cullGeometry/doCulling.
        ShaftPolygon rcvPolygon;
        ShaftPolygon srcPolygon;
        AxisAlignedBoundingBox srcBounds = AxisAlignedBoundingBox::empty();
        AxisAlignedBoundingBox rcvBounds = AxisAlignedBoundingBox::empty();

        if ( galerkinStateRef->getExactVisibility()
          && !interactionRef->getReceiverElement()->isCluster()
          && !interactionRef->getSourceElement()->isCluster() ) {
            interactionRef->getReceiverElement()->initPolygon(&rcvPolygon);
            interactionRef->getSourceElement()->initPolygon(&srcPolygon);
            shaft.constructFromPolygonToPolygon(&rcvPolygon, &srcPolygon, epsilon);
        } else {
            shaft.constructFromBoundingBoxes(
                    interactionRef->getReceiverElement()->bounds(&rcvBounds),
                    interactionRef->getSourceElement()->bounds(&srcBounds),
                    epsilon);
        }

        if ( interactionRef->getReceiverElement()->isCluster() ) {
            shaft.setShaftDontOpen(interactionRef->getReceiverElement()->getNode());
        } else {
            shaft.setShaftOmit(interactionRef->getReceiverElement()->getFaceIndex());
        }

        if ( interactionRef->getSourceElement()->isCluster() ) {
            shaft.setShaftDontOpen(interactionRef->getSourceElement()->getNode());
        } else {
            shaft.setShaftOmit(interactionRef->getSourceElement()->getFaceIndex());
        }

        /// OWN: new list given to the caller as its candidate list; deleted by
        /// `hierarchicRefinementUnCull`.
        GalerkinCandidateList *culled = new GalerkinCandidateList();
        if ( isClusteredGeometry ) {
            shaft.cullNode(galerkinStateRef->getGeometries()->getClusterRoot(), culled, galerkinStateRef->getShaftCullStrategy(), epsilon);
        } else {
            shaft.doCulling(*candidatesListRef, culled, galerkinStateRef->getShaftCullStrategy(), epsilon);
        }
        *candidatesListRef = culled;
    }
}

/**
Destroys the current geometryCandidatesList and restores the previous one (passed as
an argument)
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementUnCull(
    const GalerkinCandidateList **candidatesListRef,
    const GalerkinState *galerkinStateRef)
{
    if ( galerkinStateRef->getShaftCullMode() == DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinStateRef->getShaftCullMode() == ALWAYS_DO_SHAFT_CULLING ) {
        delete *candidatesListRef;
    }
}

/**
Link error estimation
*/

double
HierarchicalRefinementStrategy::hierRefClrTErrr(ColorRgb radiance) {
    return radiance.maximumComponent();
}

/**
Instead of computing the approximation etc... error in radiance or power
error and comparing with a radiance resp. power threshold after weighting
with importance, we modify the threshold and always compare with the error
in radiance norm as if no importance is used. This enables us to skip
estimation of some error terms if it turns out that they are not necessary
anymore
*/
double
HierarchicalRefinementStrategy::hierRefLinkErrrThrsh(
    const Interaction *interactionRef,
    const double receiverArea,
    const GalerkinState *galerkinStateRef) {
    double threshold = 0.0;

    switch ( galerkinStateRef->getErrorNorm() ) {
        case RADIANCE_ERROR:
            threshold = galerkinStateRef->getRefRadianceErrorThreshold();
            break;
        case POWER_ERROR:
            threshold = galerkinStateRef->getRefPowerErrorThresholdNumerator() / (M_PI * receiverArea);
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierRefEvalInter", "Invalid error norm");
    }

    // Weight the error with the potential of the receiver in case of view-potential
    // driven gathering (potential is used in a totally different way in shooting
    // algorithms). It is assumed that the average direct potential is about half
    // of the maximum direct potential. This way, about an equal precision is
    // obtained in the visible parts of the scene if importance is used
    // instead of weighting the error, we weight the threshold with the inverse
    if ( galerkinStateRef->getImportanceDriven() &&
         (galerkinStateRef->isJacobi() ||
          galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL) ) {
        threshold /= 2.0 * interactionRef->getReceiverElement()->getPotential() / galerkinStateRef->getRefinementMaxDirectPotential();
    }

    return threshold;
}

/**
Compute an estimate for the approximation error that would be made if the
candidate interaction were used for light transport. Use the sources un-shot
radiance when doing shooting and the total radiance when gathering
*/
double
HierarchicalRefinementStrategy::hierRefApprxErrr(
    Interaction *interactionRef,
    ColorRgb srcRho,
    ColorRgb rcvRho,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    ColorRgb error(0.0, 0.0, 0.0);
    ColorRgb srcRad(0.0, 0.0, 0.0);
    double approxError = 0.0;
    double approxError2;

    switch ( galerkinStateRef->getGalerkinIterationMethod() ) {
        case GAUSS_SEIDEL:
        case JACOBI:
            if ( interactionRef->getSourceElement()->isCluster()
              && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
                srcRad = ClusterTraversalStrategy::maxRadiance(interactionRef->getSourceElement(), galerkinStateRef, epsilon);
            } else {
                srcRad = interactionRef->getSourceElement()->getRadiance()[0];
            }

            error = rcvRho.multiply(interactionRef->getDeltaK()).multiply(srcRad);
            error = error.absolute();
            approxError = hierRefClrTErrr(error);
            break;

        case SOUTH_WELL:
            if ( interactionRef->getSourceElement()->isCluster()
              && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
                // Returns un-shot radiance for shooting
                srcRad = ClusterTraversalStrategy::sourceClusterRadiance(interactionRef, scratchRef, galerkinStateRef, epsilon);
            } else {
                srcRad = interactionRef->getSourceElement()->getUnShotRadiance()[0];
            }

            error = rcvRho.multiply(interactionRef->getDeltaK()).multiply(srcRad);
            error = error.absolute();
            approxError = hierRefClrTErrr(error);

            if ( galerkinStateRef->getImportanceDriven() && interactionRef->getReceiverElement()->isCluster() ) {
                // Make sure the interaction is also suited for transport of un-shot potential
                // from source to receiver. Note that it makes no sense to
                // subdivide receiver patches (potential is only used to help
                // choosing a radiance shooting patch
                approxError2 = (hierRefClrTErrr(srcRho)
                                * interactionRef->getDeltaK() * interactionRef->getSourceElement()->getUnShotPotential());

                // Compare potential error w.r.t. maximum direct potential or importance
                // instead of self-emitted radiance or power
                switch ( galerkinStateRef->getErrorNorm() ) {
                    case RADIANCE_ERROR:
                        approxError2 *= hierRefClrTErrr(
                            galerkinStateRef->getRadiometry().getMaxSelfEmittedRadiance()) / galerkinStateRef->getDirectPotentials()->getMaximumPotential();
                        break;
                    case POWER_ERROR:
                        approxError2 *= hierRefClrTErrr(
                            galerkinStateRef->getRadiometry().getMaxSelfEmittedPower()) / M_PI / galerkinStateRef->getDirectPotentials()->getMaximumImportance();
                        break;
                }
                if ( approxError2 > approxError ) {
                    approxError = approxError2;
                }
            }
            break;

        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierRefApprxErrr", "Invalid iteration method");
    }

    return approxError;
}

/**
Estimates the error due to the variation of the source cluster radiance
as seen from a number of sample positions on the receiver element. Especially
when intra source cluster visibility is handled with a Z-buffer algorithm,
this operation is quite expensive and should be avoided when not strictly
necessary
*/
double
HierarchicalRefinementStrategy::srcClustRadnVrtnErrr(
    Interaction *interactionRef,
    ColorRgb rcvRho,
    double receiverArea,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    double K = interactionRef->getK()[0];
    if ( K == 0.0 || rcvRho.isBlack() || interactionRef->getSourceElement()->getRadiance()[0].isBlack() ) {
        // Receiver reflectivity or coupling coefficient or source radiance is zero
        return 0.0;
    }

    Vector3Dd rcVertices[8];
    int numberOfRcVertices = interactionRef->getReceiverElement()->vertices(rcVertices);

    ColorRgb minimumSrcRad(0.0, 0.0, 0.0);
    ColorRgb maximumSrcRad(0.0, 0.0, 0.0);
    ColorRgb error(0.0, 0.0, 0.0);

    minimumSrcRad = ColorRgb(Double::MAX_VALUE, Double::MAX_VALUE, Double::MAX_VALUE);
    maximumSrcRad = ColorRgb(-Double::MAX_VALUE, -Double::MAX_VALUE, -Double::MAX_VALUE);
    for ( int i = 0; i < numberOfRcVertices; i++ ) {
        ColorRgb rad(0.0, 0.0, 0.0);
        rad = ClusterTraversalStrategy::clusterRadianceToSamplePoint(
                interactionRef->getSourceElement(), rcVertices[i], scratchRef, galerkinStateRef, epsilon);
        minimumSrcRad = minimumSrcRad.minimum(rad);
        maximumSrcRad = maximumSrcRad.maximum(rad);
    }
    error = maximumSrcRad.subtract(minimumSrcRad);

    error = rcvRho.multiply(((double)(K / receiverArea))).multiply(error);
    error = error.absolute();
    return hierRefClrTErrr(error);
}

InteractionEvaluationCode
HierarchicalRefinementStrategy::hierRefEvalInter(
    Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    ColorRgb srcRho(0.0, 0.0, 0.0);
    ColorRgb rcvRho(0.0, 0.0, 0.0);
    double error;
    double threshold;
    double receiveArea;
    double minimumArea;
    InteractionEvaluationCode code;

    if ( !galerkinStateRef->isHierarchical() ) {
        // Simply don't refine
        return ACCURATE_ENOUGH;
    }

    // Determine receiver area (projected visible area for a receiver cluster)
    // and reflectivity
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        rcvRho = ColorRgb(1.0, 1.0, 1.0);
        receiveArea = ClusterTraversalStrategy::receiverArea(interactionRef, scratchRef, galerkinStateRef, epsilon);
    } else {
        rcvRho = interactionRef->getReceiverElement()->getGalerkinState()->topLevelElement(interactionRef->getReceiverElement()->getFaceIndex())->getRd();
        receiveArea = interactionRef->getReceiverElement()->getArea();
    }

    // Determine source reflectivity
    if ( interactionRef->getSourceElement()->isCluster() ) {
        srcRho = ColorRgb(1.0, 1.0, 1.0);
    } else {
        srcRho = interactionRef->getSourceElement()->getGalerkinState()->topLevelElement(interactionRef->getSourceElement()->getFaceIndex())->getRd();
    }

    // Determine error estimate and error threshold
    threshold = hierRefLinkErrrThrsh(interactionRef, receiveArea, galerkinStateRef);
    error = hierRefApprxErrr(interactionRef, srcRho, rcvRho, scratchRef, galerkinStateRef, epsilon);

    if ( interactionRef->getSourceElement()->isCluster()
         && error < threshold
         && galerkinStateRef->getClusteringStrategy() != ISOTROPIC ) {
        error += srcClustRadnVrtnErrr(interactionRef, rcvRho, receiveArea, scratchRef, galerkinStateRef, epsilon);
    }

    // Minimal element area for which subdivision is allowed
    minimumArea = galerkinStateRef->getRefinementMinimumArea();

    code = ACCURATE_ENOUGH;
    if ( error > threshold ) {
        // A very simple but robust subdivision strategy: subdivide the
        // largest of the two elements in order to reduce the error
        if ( (!(interactionRef->getSourceElement()->isCluster()
            && (interactionRef->getSourceElement()->getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK)) )
            && (receiveArea > interactionRef->getSourceElement()->getArea()) ) {
            if ( receiveArea > minimumArea ) {
                if ( interactionRef->getReceiverElement()->isCluster() ) {
                    code = SUBDIVIDE_RECEIVER_CLUSTER;
                } else {
                    code = REGULAR_SUBDIVIDE_RECEIVER;
                }
            }
        } else {
            if ( interactionRef->getSourceElement()->isCluster() ) {
                code = SUBDIVIDE_SOURCE_CLUSTER;
            } else if ( interactionRef->getSourceElement()->getArea() > minimumArea ) {
                code = REGULAR_SUBDIVIDE_SOURCE;
            }
        }
    }

    return code;
}

/**
Light transport computation
Computes light transport over the given interaction, which is supposed to be
accurate enough for doing so. Renormalisation and reflection and such is done
once for all accumulated received radiance during push-pull
*/
void
HierarchicalRefinementStrategy::hierRefCompLightTransp(
    Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    receiverLightTransport(interactionRef, scratchRef, galerkinStateRef, epsilon);
    sourceLightTransport(interactionRef, galerkinStateRef);
}

/**
The part of light transport that writes the receiver: the number of
effectively used radiance coefficients and the received radiance. It reads
only the source radiance (frozen during gathering).

Serial Turbo C++ port: the cpp port also takes a ClusterTransportPlan (and its
sample pools), with which a parallel Jacobi worker computes ahead what the
transport over a cluster needs; this port computes it here, always
*/
void
HierarchicalRefinementStrategy::receiverLightTransport(
    const Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    // Update the number of effectively used radiance coefficients on the
    // receiver element
    int a = Math::min(interactionRef->getNumOBasisFnctnORecv(), interactionRef->getReceiverElement()->getBasisSize());
    int b = Math::min(interactionRef->getNumOBasisFnctnOSrc(), interactionRef->getSourceElement()->getBasisSize());
    if ( a > interactionRef->getReceiverElement()->getBasisUsed() ) {
        interactionRef->getReceiverElement()->setBasisUsed(((char)(a)));
    }

    /// BORROW: result of `GalerkinElement::getRadiance`, result of
    /// `GalerkinElement::getUnShotRadiance`, `linkClusterRad`; valid in this function; never
    /// deleted here.
    ColorRgb *srcRadRef;
    /// BORROW: result of `GalerkinElement::getReceivedRadiance`; valid in this function; never
    /// deleted here.
    ColorRgb *rcvRadRef;
    if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
        srcRadRef = interactionRef->getSourceElement()->getUnShotRadiance();
    } else {
        srcRadRef = interactionRef->getSourceElement()->getRadiance();
    }

    ColorRgb linkClusterRad(0.0, 0.0, 0.0);
    if ( interactionRef->getSourceElement()->isCluster() && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
        linkClusterRad = ClusterTraversalStrategy::sourceClusterRadiance(((Interaction *)(interactionRef)), scratchRef, galerkinStateRef, epsilon);
        srcRadRef = &linkClusterRad;
    }

    if ( interactionRef->getReceiverElement()->isCluster() && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
        ClusterTraversalStrategy::gatherRadiance(((Interaction *)(interactionRef)), srcRadRef, scratchRef, galerkinStateRef, epsilon);
    } else {
        rcvRadRef = interactionRef->getReceiverElement()->getReceivedRadiance();
        if ( interactionRef->getNumOBasisFnctnORecv() == 1 && interactionRef->getNumOBasisFnctnOSrc() == 1 ) {
            rcvRadRef[0] = rcvRadRef[0].addScaled(interactionRef->getK()[0], srcRadRef[0]);
        } else {
            for ( int alpha = 0; alpha < a; alpha++ ) {
                for ( int beta = 0; beta < b; beta++ ) {
                    rcvRadRef[alpha] = rcvRadRef[alpha].addScaled(interactionRef->getK()[alpha * interactionRef->getNumOBasisFnctnOSrc() + beta], srcRadRef[beta]);
                }
            }
        }
    }

    if ( galerkinStateRef->getImportanceDriven() && galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
        double K = interactionRef->getK()[0];
        ColorRgb srcRho(0.0, 0.0, 0.0);
        if ( interactionRef->getSourceElement()->isCluster() ) {
            srcRho = ColorRgb(1.0, 1.0, 1.0);
        } else {
            srcRho = interactionRef->getSourceElement()->getGalerkinState()->topLevelElement(interactionRef->getSourceElement()->getFaceIndex())->getRd();
        }
        /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never
        /// deleted here.
        GalerkinElement *potentialReceiverRef = interactionRef->getReceiverElement();
        potentialReceiverRef->setReceivedPotential(potentialReceiverRef->getReceivedPotential() +
            ((double)(K * hierRefClrTErrr(srcRho) * interactionRef->getSourceElement()->getUnShotPotential())));
    }
}

/**
The part of light transport that writes the source: the number of effectively
used radiance coefficients and, for importance-driven gathering, the received
potential. It reads only the receiver potential (frozen during gathering)
*/
void
HierarchicalRefinementStrategy::sourceLightTransport(
    const Interaction *interactionRef,
    const GalerkinState *galerkinStateRef)
{
    int b = Math::min(interactionRef->getNumOBasisFnctnOSrc(), interactionRef->getSourceElement()->getBasisSize());
    if ( b > interactionRef->getSourceElement()->getBasisUsed() ) {
        interactionRef->getSourceElement()->setBasisUsed(((char)(b)));
    }

    if ( galerkinStateRef->getImportanceDriven() ) {
        if ( galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ||
             galerkinStateRef->isJacobi() ) {
            double K = interactionRef->getK()[0];
            ColorRgb rcvRho(0.0, 0.0, 0.0);
            if ( interactionRef->getReceiverElement()->isCluster() ) {
                rcvRho = ColorRgb(1.0, 1.0, 1.0);
            } else {
                rcvRho = interactionRef->getReceiverElement()->getGalerkinState()->topLevelElement(interactionRef->getReceiverElement()->getFaceIndex())->getRd();
            }
            /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never
            /// deleted here.
            GalerkinElement *potentialReceiverRef = interactionRef->getSourceElement();
            potentialReceiverRef->setReceivedPotential(potentialReceiverRef->getReceivedPotential() +
                ((double)(K * hierRefClrTErrr(rcvRho) * interactionRef->getReceiverElement()->getPotential())));
        } else if ( galerkinStateRef->getGalerkinIterationMethod() != SOUTH_WELL ) {
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierRefCompLightTransp", "Did you introduce a new iteration method or so??");
        }
    }
}

/**
Refinement procedures
*/

/**
Computes the form factor and error estimation coefficients. If the form factor
is not zero, the data is filled in the INTERACTION pointed to by 'interaction'
and true is returned. If the elements don't interact, false is returned
*/
int
HierarchicalRefinementStrategy::hierRefCreateSubdivLink(
    const GalerkinCandidateList *candidatesListRef,
    GalerkinElement *receiverElementRef,
    GalerkinElement *sourceElementRef,
    Interaction *interactionRef,
    const GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    interactionRef->setReceiverElement(receiverElementRef);
    interactionRef->setSourceElement(sourceElementRef);

    // Always a constant approximation on cluster elements
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        interactionRef->setNumOBasisFnctnORecv(1);
    } else {
        interactionRef->setNumOBasisFnctnORecv(receiverElementRef->getBasisSize());
    }

    if ( interactionRef->getSourceElement()->isCluster() ) {
        interactionRef->setNumOBasisFnctnOSrc(1);
    } else {
        interactionRef->setNumOBasisFnctnOSrc(sourceElementRef->getBasisSize());
    }

    const BOOLEAN isSceneGeometry = (candidatesListRef == galerkinStateRef->getSceneWorld());
    const BOOLEAN isClusteredGeometry = (candidatesListRef == galerkinStateRef->getClusterWorld());
    FormFactorStrategy::cmptAreaTAreaFormFactorVis(
        workspaceRef->getVisibilityWorkspace(),
        workspaceRef->getFormFactorWorkspace(),
        candidatesListRef,
        isSceneGeometry,
        isClusteredGeometry,
        interactionRef,
        galerkinStateRef,
        epsilon);

    return interactionRef->getVisibility() != 0;
}

/**
Duplicates the INTERACTION data and stores it with the receivers interactions
if doing gathering and with the source for shooting
*/
void
HierarchicalRefinementStrategy::hierRefStoreInter(
    Interaction *interactionRef,
    const GalerkinState *galerkinStateRef)
{
    /// BORROW: result of `Interaction::interactionDuplicate`; valid in this function; never deleted
    /// here.
    Interaction *newInteractionRef = Interaction::interactionDuplicate(interactionRef);

    if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
        interactionRef->getSourceElement()->addInteraction(newInteractionRef);
    } else {
        interactionRef->getReceiverElement()->addInteraction(newInteractionRef);
    }
}

void
HierarchicalRefinementStrategy::refineSubInteraction(
    const GalerkinCandidateList *candidatesListRef,
    GalerkinElement *receiverElementRef,
    GalerkinElement *sourceElementRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: result of `Interaction::createWork`; valid in this function; never deleted here.
    Interaction *subInteractionRef = Interaction::createWork(galerkinStateRef);

    /// BORROW: parameter `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *candidatesRef = candidatesListRef;
    if ( hierRefCreateSubdivLink(
            candidatesRef,
            receiverElementRef,
            sourceElementRef,
            subInteractionRef,
            galerkinStateRef,
            workspaceRef,
            epsilon) &&
         !refineRecursive(
            &candidatesRef,
            subInteractionRef,
            galerkinStateRef,
            workspaceRef,
            epsilon) ) {
        hierRefStoreInter(subInteractionRef, galerkinStateRef);
    }

    Interaction::releaseWork(subInteractionRef);
}

/**
Subdivides the source element, creates sub-interactions and refines. If the
sub-interactions do not need to be refined any further, they are added to
either the sources, either the receivers interaction list, depending on the
iteration method being used. This routine always replaces interaction with
lower level sub-interactions
*/
void
HierarchicalRefinementStrategy::hierRefRegSbdvdSrc(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    BOOLEAN isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    sourceElementRef->regularSubDivide(epsilon);
    for ( int i = 0; i < 4; i++ ) {
        /// BORROW: element of `getRegularSubElements`; valid in this function; never deleted here.
        GalerkinElement *childRef = ((GalerkinElement *)(sourceElementRef->getRegularSubElements()[i]));
        refineSubInteraction(*candidatesListRef, receiverElementRef, childRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Same, but subdivides the receiver element
*/
void
HierarchicalRefinementStrategy::hierRefRegSbdvdRecv(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    BOOLEAN isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    receiverElementRef->regularSubDivide(epsilon);
    for ( int i = 0; i < 4; i++ ) {
        /// BORROW: element of `getRegularSubElements`; valid in this function; never deleted here.
        GalerkinElement *childRef = ((GalerkinElement *)(receiverElementRef->getRegularSubElements()[i]));
        refineSubInteraction(*candidatesListRef, childRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Replace the interaction by interactions with the sub-clusters of the source,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierRefSbdvdSrcClust(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    BOOLEAN isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    for ( int i = 0;
          sourceElementRef->getIrregularSubElements() != NULL && i < sourceElementRef->getIrregularSubElements()->size();
          i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        GalerkinElement *childElementRef = ((GalerkinElement *)(sourceElementRef->getIrregularSubElements()->get(i)));
        if ( !childElementRef->isCluster() ) {
            const PlanarFace &theFace = childElementRef->getFace();
            if ( (receiverElementRef->isCluster()
              && receiverElementRef->getClusterBounds().isBehindPlane(theFace.getNormal(), theFace.getPlaneConstant())) ||
                (!receiverElementRef->isCluster() && !receiverElementRef->getFace().facing(theFace)) ) {
                continue;
            }
        }
        refineSubInteraction(*candidatesListRef, receiverElementRef, childElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Replace the interaction by interactions with the sub-clusters of the receiver,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierRefSbdvdRecvClust(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    BOOLEAN isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    for ( int i = 0;
          receiverElementRef->getIrregularSubElements() != NULL && i < receiverElementRef->getIrregularSubElements()->size();
          i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        GalerkinElement *childRef = ((GalerkinElement *)(receiverElementRef->getIrregularSubElements()->get(i)));
        if ( !childRef->isCluster() ) {
            const PlanarFace &theFace = childRef->getFace();
            if ( (sourceElementRef->isCluster()
               && sourceElementRef->getClusterBounds().isBehindPlane(theFace.getNormal(), theFace.getPlaneConstant())) ||
                (!sourceElementRef->isCluster() && !sourceElementRef->getFace().facing(theFace)) ) {
                continue;
            }
        }
        refineSubInteraction(*candidatesListRef, childRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Recursively refines the interaction. Returns true if the interaction was
effectively refined, so the specified interaction can be deleted. Returns false
if the interaction was not refined and is to be retained. If the interaction
does not need to be refined, light transport over the interaction is computed
*/
BOOLEAN
HierarchicalRefinementStrategy::refineRecursive(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    BOOLEAN refined = FALSE;

    BOOLEAN isClusteredGeometry = (*candidatesListRef == galerkinStateRef->getClusterWorld());
    switch ( hierRefEvalInter(interactionRef, workspaceRef->getScratchVisibilityWorkspace(), galerkinStateRef, epsilon) ) {
        case ACCURATE_ENOUGH:
            hierRefCompLightTransp(interactionRef, workspaceRef->getScratchVisibilityWorkspace(), galerkinStateRef, epsilon);
            refined = FALSE;
            break;
        case REGULAR_SUBDIVIDE_SOURCE:
            hierRefRegSbdvdSrc(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = TRUE;
            break;
        case REGULAR_SUBDIVIDE_RECEIVER:
            hierRefRegSbdvdRecv(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = TRUE;
            break;
        case SUBDIVIDE_SOURCE_CLUSTER:
            hierRefSbdvdSrcClust(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = TRUE;
            break;
        case SUBDIVIDE_RECEIVER_CLUSTER:
            hierRefSbdvdRecvClust(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = TRUE;
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "refineRecursive", "Invalid result from hierRefEvalInter()");
    }

    return refined;
}

/**
Candidate occluder list for a pair of patches, note it is changed inside the methods!
*/
BOOLEAN
HierarchicalRefinementStrategy::refineInteraction(
    Interaction *interactionRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::getClusterWorld`; valid in this function; never deleted
    /// here.
    const GalerkinCandidateList *candidateOccluderListRef = galerkinStateRef->getClusterWorld();

    if ( galerkinStateRef->getExactVisibility() && interactionRef->getVisibility() == 255 ) {
        candidateOccluderListRef = NULL;
    }

    // We know for sure that there is full visibility
    return refineRecursive(&candidateOccluderListRef, interactionRef, galerkinStateRef, workspaceRef, epsilon);
}

/**
Refines and computes light transport over all interactions of the given
toplevel element
*/
void
HierarchicalRefinementStrategy::refineInteractionsRecursive(
    const GalerkinElement *parentElementRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    // Interactions will only be replaced by lower level interactions. We try refinement
    // beginning at the lowest levels in the hierarchy and working upwards to
    // prevent already refined interactions from being tested for refinement
    // again
    for ( int i = 0;
          parentElementRef->getIrregularSubElements() != NULL && i < parentElementRef->getIrregularSubElements()->size();
          i++ ) {
        refineInteractionsRecursive(
            ((GalerkinElement *)(parentElementRef->getIrregularSubElements()->get(i))),
            galerkinStateRef,
            workspaceRef,
            epsilon);
    }

    if ( parentElementRef->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            refineInteractionsRecursive(
                ((GalerkinElement *)(parentElementRef->getRegularSubElements()[i])),
                galerkinStateRef,
                workspaceRef,
                epsilon);
        }
    }

    // Iterate over the interactions. Refined interactions are removed with
    // order-preserving in-place compaction to avoid one temporary list per element.
    // Only the interactions present when the loop starts are refined: the links
    // that their refinement stores in this same list (the receiver kept, the
    // source subdivided) already had their light transport when created. The
    // original RenderPark prepends them (InteractionListAdd), out of the
    // iteration's way; this list appends them, so they are kept but not
    // visited, or their light would be transported twice in the iteration
    const int numberOfInteractions = parentElementRef->getNumberOfInteractions();
    int writeIndex = 0;
    for ( int readIndex = 0; readIndex < parentElementRef->getNumberOfInteractions(); readIndex++ ) {
        /// BORROW: result of `GalerkinElement::getInteraction`; valid in this function; never
        /// deleted here.
        Interaction *interactionRef = parentElementRef->getInteraction(readIndex);
        if ( readIndex < numberOfInteractions && refineInteraction(interactionRef, galerkinStateRef, workspaceRef, epsilon) ) {
            Interaction::interactionDestroy(interactionRef);
        } else {
            if ( writeIndex != readIndex ) {
                parentElementRef->setInteraction(writeIndex, interactionRef);
            }
            writeIndex++;
        }
    }
    parentElementRef->truncateInteractions(writeIndex);
}

void
HierarchicalRefinementStrategy::refineInteractions(
    const GalerkinElement *parentElementRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    prepareRefinementIterationState(galerkinStateRef);
    RefinementWorkspace workspace(
        galerkinStateRef->getVisibilityWorkspace(),
        galerkinStateRef->getFormFactorWorkspace(),
        galerkinStateRef->getScratchVisibilityWorkspace());
    refineInteractionsRecursive(parentElementRef, galerkinStateRef, &workspace, epsilon);
}
