/**
Hierarchical refinement
*/

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/galerkin/shaftCulling/Shaft.h"

void
HierarchicalRefinementStrategy::prepareRefinementIterationState(GalerkinState *galerkinState) {
    const SceneRadiometry *radiometry = galerkinState->getSceneRadiometry();
    galerkinState->refinementMinimumArea =
        radiometry->getTotalArea() * galerkinState->relMinElemArea;
    galerkinState->refinementRadianceErrorThreshold =
        hierRefClrTErrr(radiometry->getMaxSelfEmittedRadiance())
        * galerkinState->relLinkErrorThreshold;
    galerkinState->refinementPowerErrorThresholdNumerator =
        hierRefClrTErrr(radiometry->getMaxSelfEmittedPower())
        * galerkinState->relLinkErrorThreshold;
    galerkinState->refinementMaxDirectPotential =
        galerkinState->getDirectPotentials()->getMaximumPotential();
}

/**
Does shaft-culling between elements in a interaction (if the user asked for it).
Updates the *candidatesList. Returns the old candidate list, so it can be restored
later (using hierarchicRefinementUnCull())
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementCull(
    const Scene *scene,
    ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    const GalerkinState *galerkinState,
    double epsilon)
{
    if ( *candidatesList == NULL ) {
        return;
    }

    if ( galerkinState->shaftCullMode == DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinState->shaftCullMode == ALWAYS_DO_SHAFT_CULLING ) {
        Shaft shaft;
        // Keep these temporaries alive during the full culling pass because Shaft
        // stores references used later in cullGeometry/doCulling.
        Polygon rcvPolygon;
        Polygon srcPolygon;
        AxisAlignedBoundingBox srcBounds= AxisAlignedBoundingBox::empty();
        AxisAlignedBoundingBox rcvBounds= AxisAlignedBoundingBox::empty();

        if ( galerkinState->exactVisibility
          && !interaction->getReceiverElement()->isCluster()
          && !interaction->getSourceElement()->isCluster() ) {
            interaction->getReceiverElement()->initPolygon(&rcvPolygon);
            interaction->getSourceElement()->initPolygon(&srcPolygon);
            shaft.constructFromPolygonToPolygon(&rcvPolygon, &srcPolygon, epsilon);
        } else {
            shaft.constructFromBoundingBoxes(
                    interaction->getReceiverElement()->bounds(&rcvBounds),
                    interaction->getSourceElement()->bounds(&srcBounds),
                    epsilon);
        }

        if ( interaction->getReceiverElement()->isCluster() ) {
            shaft.setShaftDontOpen(interaction->getReceiverElement()->getGeometry());
        } else {
            shaft.setShaftOmit(interaction->getReceiverElement()->getPatch());
        }

        if ( interaction->getSourceElement()->isCluster() ) {
            shaft.setShaftDontOpen(interaction->getSourceElement()->getGeometry());
        } else {
            shaft.setShaftOmit(interaction->getSourceElement()->getPatch());
        }

        if ( isClusteredGeometry ) {
            ArrayList<RpkGeometry*> *arr = new ArrayList<RpkGeometry*>();
            shaft.cullGeometry(scene->clusteredRootGeometry, arr, galerkinState->shaftCullStrategy, epsilon);
            *candidatesList = arr;
        } else {
            ArrayList<RpkGeometry*> *arr = new ArrayList<RpkGeometry*>();
            shaft.doCulling(*candidatesList, arr, galerkinState->shaftCullStrategy, epsilon);
            *candidatesList = arr;
        }
    }
}

/**
Destroys the current geometryCandidatesList and restores the previous one (passed as
an argument)
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementUnCull(
    ArrayList<RpkGeometry *> **candidatesList,
    const GalerkinState *galerkinState)
{
    if ( galerkinState->shaftCullMode == DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinState->shaftCullMode == ALWAYS_DO_SHAFT_CULLING ) {
        Shaft::freeCandidateList(*candidatesList);
    }
}

/**
Link error estimation
*/

double
HierarchicalRefinementStrategy::hierRefClrTErrr(ColorRgbMutable radiance) {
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
    const Interaction *interaction,
    const double receiverArea,
    const GalerkinState *galerkinState) {
    double threshold = 0.0;

    switch ( galerkinState->errorNorm ) {
        case RADIANCE_ERROR:
            threshold = galerkinState->refinementRadianceErrorThreshold;
            break;
        case POWER_ERROR:
            threshold = galerkinState->refinementPowerErrorThresholdNumerator / (M_PI * receiverArea);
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
    if ( galerkinState->importanceDriven &&
         (galerkinState->isJacobi() ||
          galerkinState->galerkinIterationMethod == GAUSS_SEIDEL) ) {
        threshold /= 2.0 * interaction->getReceiverElement()->getPotential() / galerkinState->refinementMaxDirectPotential;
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
    Interaction *interaction,
    ColorRgbMutable srcRho,
    ColorRgbMutable rcvRho,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    ColorRgbMutable error;
    ColorRgbMutable srcRad;
    double approxError = 0.0;
    double approxError2 = 0.0;

    switch ( galerkinState->galerkinIterationMethod ) {
        case GAUSS_SEIDEL:
        case JACOBI:
            if ( interaction->getSourceElement()->isCluster()
              && interaction->getSourceElement() != interaction->getReceiverElement() ) {
                srcRad = ClusterTraversalStrategy::maxRadiance(interaction->getSourceElement(), galerkinState, epsilon);
            } else {
                srcRad = interaction->getSourceElement()->getRadiance()[0];
            }

            error.scalarProductScaled(rcvRho, interaction->getDeltaK(), srcRad);
            error.abs();
            approxError = hierRefClrTErrr(error);
            break;

        case SOUTH_WELL:
            if ( interaction->getSourceElement()->isCluster()
              && interaction->getSourceElement() != interaction->getReceiverElement() ) {
                // Returns un-shot radiance for shooting
                srcRad = ClusterTraversalStrategy::sourceClusterRadiance(interaction, scratch, galerkinState, epsilon);
            } else {
                srcRad = interaction->getSourceElement()->getUnShotRadiance()[0];
            }

            error.scalarProductScaled(rcvRho, interaction->getDeltaK(), srcRad);
            error.abs();
            approxError = hierRefClrTErrr(error);

            if ( galerkinState->importanceDriven && interaction->getReceiverElement()->isCluster() ) {
                // Make sure the interaction is also suited for transport of un-shot potential
                // from source to receiver. Note that it makes no sense to
                // subdivide receiver patches (potential is only used to help
                // choosing a radiance shooting patch
                approxError2 = (hierRefClrTErrr(srcRho)
                                * interaction->getDeltaK() * interaction->getSourceElement()->getUnShotPotential());

                // Compare potential error w.r.t. maximum direct potential or importance
                // instead of self-emitted radiance or power
                switch ( galerkinState->errorNorm ) {
                    case RADIANCE_ERROR:
                        approxError2 *= hierRefClrTErrr(
                            galerkinState->getSceneRadiometry()->getMaxSelfEmittedRadiance()) / galerkinState->getDirectPotentials()->getMaximumPotential();
                        break;
                    case POWER_ERROR:
                        approxError2 *= hierRefClrTErrr(
                            galerkinState->getSceneRadiometry()->getMaxSelfEmittedPower()) / M_PI / galerkinState->getDirectPotentials()->getMaximumImportance();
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
    Interaction *interaction,
    ColorRgbMutable rcvRho,
    double receiverArea,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    double K = interaction->getK()[0];
    if ( K == 0.0 || rcvRho.isBlack() || interaction->getSourceElement()->getRadiance()[0].isBlack() ) {
        // Receiver reflectivity or coupling coefficient or source radiance is zero
        return 0.0;
    }

    Vector3Dd rcVertices[8];
    int numberOfRcVertices = interaction->getReceiverElement()->vertices(rcVertices);

    ColorRgbMutable minimumSrcRad;
    ColorRgbMutable maximumSrcRad;
    ColorRgbMutable error;

    minimumSrcRad = ColorRgbMutable(Double::MAX_VALUE, Double::MAX_VALUE, Double::MAX_VALUE);
    maximumSrcRad = ColorRgbMutable(-Double::MAX_VALUE, -Double::MAX_VALUE, -Double::MAX_VALUE);
    for ( int i = 0; i < numberOfRcVertices; i++ ) {
        ColorRgbMutable rad;
        rad = ClusterTraversalStrategy::clusterRadianceToSamplePoint(
                interaction->getSourceElement(), rcVertices[i], scratch, galerkinState, epsilon);
        minimumSrcRad.minimum(minimumSrcRad, rad);
        maximumSrcRad.maximum(maximumSrcRad, rad);
    }
    error.subtract(maximumSrcRad, minimumSrcRad);

    error.scalarProductScaled(rcvRho, ((double)(K / receiverArea)), error);
    error.abs();
    return hierRefClrTErrr(error);
}

InteractionEvaluationCode
HierarchicalRefinementStrategy::hierRefEvalInter(
    Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    ColorRgbMutable srcRho;
    ColorRgbMutable rcvRho;
    double error;
    double threshold;
    double receiveArea;
    double minimumArea;
    InteractionEvaluationCode code;

    if ( !galerkinState->hierarchical ) {
        // Simply don't refine
        return ACCURATE_ENOUGH;
    }

    // Determine receiver area (projected visible area for a receiver cluster)
    // and reflectivity
    if ( interaction->getReceiverElement()->isCluster() ) {
        rcvRho = ColorRgbMutable(1.0, 1.0, 1.0);
        receiveArea = ClusterTraversalStrategy::receiverArea(interaction, scratch, galerkinState, epsilon);
    } else {
        rcvRho = interaction->getReceiverElement()->getGalerkinState()->topLevelElement(interaction->getReceiverElement()->getPatch())->getRd();
        receiveArea = interaction->getReceiverElement()->getArea();
    }

    // Determine source reflectivity
    if ( interaction->getSourceElement()->isCluster() ) {
        srcRho = ColorRgbMutable(1.0, 1.0, 1.0);
    } else {
        srcRho = interaction->getSourceElement()->getGalerkinState()->topLevelElement(interaction->getSourceElement()->getPatch())->getRd();
    }

    // Determine error estimate and error threshold
    threshold = hierRefLinkErrrThrsh(interaction, receiveArea, galerkinState);
    error = hierRefApprxErrr(interaction, srcRho, rcvRho, scratch, galerkinState, epsilon);

    if ( interaction->getSourceElement()->isCluster()
         && error < threshold
         && galerkinState->clusteringStrategy != ISOTROPIC ) {
        error += srcClustRadnVrtnErrr(interaction, rcvRho, receiveArea, scratch, galerkinState, epsilon);
    }

    // Minimal element area for which subdivision is allowed
    minimumArea = galerkinState->refinementMinimumArea;

    code = ACCURATE_ENOUGH;
    if ( error > threshold ) {
        // A very simple but robust subdivision strategy: subdivide the
        // largest of the two elements in order to reduce the error
        if ( (!(interaction->getSourceElement()->isCluster()
            && (interaction->getSourceElement()->getFlags() & IS_LIGHT_SOURCE_MASK)) )
            && (receiveArea > interaction->getSourceElement()->getArea()) ) {
            if ( receiveArea > minimumArea ) {
                if ( interaction->getReceiverElement()->isCluster() ) {
                    code = SUBDIVIDE_RECEIVER_CLUSTER;
                } else {
                    code = REGULAR_SUBDIVIDE_RECEIVER;
                }
            }
        } else {
            if ( interaction->getSourceElement()->isCluster() ) {
                code = SUBDIVIDE_SOURCE_CLUSTER;
            } else if ( interaction->getSourceElement()->getArea() > minimumArea ) {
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
    Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    receiverLightTransport(interaction, scratch, galerkinState, epsilon);
    sourceLightTransport(interaction, galerkinState);
}

/**
The part of light transport that writes the receiver: the number of
effectively used radiance coefficients and the received radiance. It reads
only the source radiance (frozen during gathering).
Serial Turbo C++ port: the cpp port also takes a ClusterTransportPlan (and its
sample pools), what a parallel Jacobi worker computed ahead with the scratch
visibility renderer; this port computes it here, as the cpp port does with no
plan
*/
void
HierarchicalRefinementStrategy::receiverLightTransport(
    const Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState, double epsilon)
{
    // Update the number of effectively used radiance coefficients on the
    // receiver element
    int a = Math::min(interaction->getNumOBasisFnctnORecv(), interaction->getReceiverElement()->getBasisSize());
    int b = Math::min(interaction->getNumOBasisFnctnOSrc(), interaction->getSourceElement()->getBasisSize());
    if ( a > interaction->getReceiverElement()->getBasisUsed() ) {
        interaction->getReceiverElement()->setBasisUsed(((char)(a)));
    }

    ColorRgbMutable *srcRad;
    ColorRgbMutable *rcvRad;
    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        srcRad = interaction->getSourceElement()->getUnShotRadiance();
    } else {
        srcRad = interaction->getSourceElement()->getRadiance();
    }

    ColorRgbMutable linkClusterRad;
    if ( interaction->getSourceElement()->isCluster() && interaction->getSourceElement() != interaction->getReceiverElement() ) {
        linkClusterRad = ClusterTraversalStrategy::sourceClusterRadiance(((Interaction *)(interaction)), scratch, galerkinState, epsilon);
        srcRad = &linkClusterRad;
    }

    if ( interaction->getReceiverElement()->isCluster() && interaction->getSourceElement() != interaction->getReceiverElement() ) {
        ClusterTraversalStrategy::gatherRadiance(((Interaction *)(interaction)), srcRad, scratch, galerkinState, epsilon);
    } else {
        rcvRad = interaction->getReceiverElement()->getReceivedRadiance();
        if ( interaction->getNumOBasisFnctnORecv() == 1 && interaction->getNumOBasisFnctnOSrc() == 1 ) {
            rcvRad[0].addScaled(rcvRad[0], interaction->getK()[0], srcRad[0]);
        } else {
            for ( int alpha = 0; alpha < a; alpha++ ) {
                for ( int beta = 0; beta < b; beta++ ) {
                    rcvRad[alpha].addScaled(
                            rcvRad[alpha],
                            interaction->getK()[alpha * interaction->getNumOBasisFnctnOSrc() + beta],
                            srcRad[beta]);
                }
            }
        }
    }

    if ( galerkinState->importanceDriven && galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        double K = interaction->getK()[0];
        ColorRgbMutable srcRho;
        if ( interaction->getSourceElement()->isCluster() ) {
            srcRho = ColorRgbMutable(1.0, 1.0, 1.0);
        } else {
            srcRho = interaction->getSourceElement()->getGalerkinState()->topLevelElement(interaction->getSourceElement()->getPatch())->getRd();
        }
        interaction->getReceiverElement()->setReceivedPotential(interaction->getReceiverElement()->getReceivedPotential() + (((double)(K * hierRefClrTErrr(srcRho) * interaction->getSourceElement()->getUnShotPotential()))));
    }
}

/**
The part of light transport that writes the source: the number of effectively
used radiance coefficients and, for importance-driven gathering, the received
potential. It reads only the receiver potential (frozen during gathering)
*/
void
HierarchicalRefinementStrategy::sourceLightTransport(
    const Interaction *interaction,
    const GalerkinState *galerkinState)
{
    int b = Math::min(interaction->getNumOBasisFnctnOSrc(), interaction->getSourceElement()->getBasisSize());
    if ( b > interaction->getSourceElement()->getBasisUsed() ) {
        interaction->getSourceElement()->setBasisUsed(((char)(b)));
    }

    if ( galerkinState->importanceDriven ) {
        if ( galerkinState->galerkinIterationMethod == GAUSS_SEIDEL ||
             galerkinState->isJacobi() ) {
            double K = interaction->getK()[0];
            ColorRgbMutable rcvRho;
            if ( interaction->getReceiverElement()->isCluster() ) {
                rcvRho = ColorRgbMutable(1.0, 1.0, 1.0);
            } else {
                rcvRho = interaction->getReceiverElement()->getGalerkinState()->topLevelElement(interaction->getReceiverElement()->getPatch())->getRd();
            }
            interaction->getSourceElement()->setReceivedPotential(interaction->getSourceElement()->getReceivedPotential() + (((double)(K * hierRefClrTErrr(rcvRho) * interaction->getReceiverElement()->getPotential()))));
        } else if ( galerkinState->galerkinIterationMethod != SOUTH_WELL ) {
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
    const Scene *scene,
    const ArrayList<RpkGeometry *> *candidatesList,
    GalerkinElement *receiverElement,
    GalerkinElement *sourceElement,
    Interaction *interaction,
    const GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    interaction->setReceiverElement(receiverElement);
    interaction->setSourceElement(sourceElement);

    // Always a constant approximation on cluster elements
    if ( interaction->getReceiverElement()->isCluster() ) {
        interaction->setNumOBasisFnctnORecv(1);
    } else {
        interaction->setNumOBasisFnctnORecv(receiverElement->getBasisSize());
    }

    if ( interaction->getSourceElement()->isCluster() ) {
        interaction->setNumOBasisFnctnOSrc(1);
    } else {
        interaction->setNumOBasisFnctnOSrc(sourceElement->getBasisSize());
    }

    const bool isSceneGeometry = (candidatesList == scene->geometryList);
    const bool isClusteredGeometry = (candidatesList == scene->clusteredGeometryList);
    FormFactorStrategy::cmptAreaTAreaFormFactorVis(
        scene->getSceneQuery(),
        workspace->getSceneQueryWorkspace(),
        workspace->getFormFactorWorkspace(),
        candidatesList,
        isSceneGeometry,
        isClusteredGeometry,
        interaction,
        galerkinState,
        epsilon);

    return interaction->getVisibility() != 0;
}

/**
Duplicates the INTERACTION data and stores it with the receivers interactions
if doing gathering and with the source for shooting
*/
void
HierarchicalRefinementStrategy::hierRefStoreInter(
    Interaction *interaction,
    const GalerkinState *galerkinState)
{
    Interaction *newInteraction = Interaction::interactionDuplicate(interaction);

    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        interaction->getSourceElement()->addInteraction(newInteraction);
    } else {
        interaction->getReceiverElement()->addInteraction(newInteraction);
    }
}

/**
Creates the interaction between the receiver and the source (sub-elements of
a refined interaction), refines it and, if it needs no further refinement,
stores it
*/
void
HierarchicalRefinementStrategy::refineSubInteraction(
    const Scene *scene,
    ArrayList<RpkGeometry *> *candidatesList,
    GalerkinElement *receiverElement,
    GalerkinElement *sourceElement,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    Interaction *subInteraction = Interaction::createWork(galerkinState);

    ArrayList<RpkGeometry *> *candidates = candidatesList;
    if ( hierRefCreateSubdivLink(
            scene,
            candidates,
            receiverElement,
            sourceElement,
            subInteraction,
            galerkinState,
            workspace,
            epsilon) &&
         !refineRecursive(
            scene,
            &candidates,
            subInteraction,
            galerkinState,
            workspace, epsilon) ) {
        hierRefStoreInter(subInteraction, galerkinState);
    }

    Interaction::releaseWork(subInteraction);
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
    const Scene *scene,
    ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    GalerkinElement *sourceElement = interaction->getSourceElement();
    GalerkinElement *receiverElement = interaction->getReceiverElement();

    sourceElement->regularSubDivide(epsilon);
    for ( int i = 0; i < 4; i++ ) {
        GalerkinElement *child = ((GalerkinElement *)(sourceElement->getRegularSubElements()[i]));
        refineSubInteraction(scene, *candidatesList, receiverElement, child, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Same, but subdivides the receiver element
*/
void
HierarchicalRefinementStrategy::hierRefRegSbdvdRecv(
    const Scene *scene,
    ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    GalerkinElement *sourceElement = interaction->getSourceElement();
    GalerkinElement *receiverElement = interaction->getReceiverElement();

    receiverElement->regularSubDivide(epsilon);
    for ( int i = 0; i < 4; i++ ) {
        GalerkinElement *child = ((GalerkinElement *)(receiverElement->getRegularSubElements()[i]));
        refineSubInteraction(scene, *candidatesList, child, sourceElement, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Replace the interaction by interactions with the sub-clusters of the source,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierRefSbdvdSrcClust(
    const Scene *scene,
    ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    const GalerkinElement *sourceElement = interaction->getSourceElement();
    GalerkinElement *receiverElement = interaction->getReceiverElement();

    for ( int i = 0;
          sourceElement->getIrregularSubElements() != NULL && i < sourceElement->getIrregularSubElements()->size();
          i++ ) {
        GalerkinElement *childElement = ((GalerkinElement *)(sourceElement->getIrregularSubElements()->get(i)));
        if ( !childElement->isCluster() ) {
            const Patch *thePatch = childElement->getPatch();
            if ( (receiverElement->isCluster()
              && receiverElement->getGeometry()->getBoundingBox().isBehindPlane(thePatch->normal, thePatch->planeConstant)) ||
                (!receiverElement->isCluster() && !receiverElement->getPatch()->facing(thePatch)) ) {
                continue;
            }
        }
        refineSubInteraction(scene, *candidatesList, receiverElement, childElement, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Replace the interaction by interactions with the sub-clusters of the receiver,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierRefSbdvdRecvClust(
    const Scene *scene,
    ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    GalerkinElement *sourceElement = interaction->getSourceElement();
    const GalerkinElement *receiverElement = interaction->getReceiverElement();

    for ( int i = 0;
          receiverElement->getIrregularSubElements() != NULL && i < receiverElement->getIrregularSubElements()->size();
          i++ ) {
        GalerkinElement *child = ((GalerkinElement *)(receiverElement->getIrregularSubElements()->get(i)));
        if ( !child->isCluster() ) {
            const Patch *thePatch = child->getPatch();
            if ( (sourceElement->isCluster()
               && sourceElement->getGeometry()->getBoundingBox().isBehindPlane(thePatch->normal, thePatch->planeConstant)) ||
                (!sourceElement->isCluster() && !sourceElement->getPatch()->facing(thePatch)) ) {
                continue;
            }
        }
        refineSubInteraction(scene, *candidatesList, child, sourceElement, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Recursively refines the interaction. Returns true if the interaction was
effectively refined, so the specified interaction can be deleted. Returns false
if the interaction was not refined and is to be retained. If the interaction
does not need to be refined, light transport over the interaction is computed
*/
bool
HierarchicalRefinementStrategy::refineRecursive(
    const Scene *scene,
    ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    bool refined = false;

    bool isClusteredGeometry = (*candidatesList == scene->clusteredGeometryList);
    switch ( hierRefEvalInter(interaction, workspace->getScratchVisibilityWorkspace(), galerkinState, epsilon) ) {
        case ACCURATE_ENOUGH:
            hierRefCompLightTransp(interaction, workspace->getScratchVisibilityWorkspace(), galerkinState, epsilon);
            refined = false;
            break;
        case REGULAR_SUBDIVIDE_SOURCE:
            hierRefRegSbdvdSrc(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        case REGULAR_SUBDIVIDE_RECEIVER:
            hierRefRegSbdvdRecv(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        case SUBDIVIDE_SOURCE_CLUSTER:
            hierRefSbdvdSrcClust(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        case SUBDIVIDE_RECEIVER_CLUSTER:
            hierRefSbdvdRecvClust(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "refineRecursive", "Invalid result from hierRefEvalInter()");
    }

    return refined;
}

/**
Candidate occluder list for a pair of patches, note it is changed inside the methods!
*/
bool
HierarchicalRefinementStrategy::refineInteraction(
    const Scene *scene,
    Interaction *interaction,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    ArrayList<RpkGeometry *> *candidateOccluderList = scene->clusteredGeometryList;

    if ( galerkinState->exactVisibility && interaction->getVisibility() == 255 ) {
        candidateOccluderList = NULL;
    }

    // We know for sure that there is full visibility
    return refineRecursive(scene, &candidateOccluderList, interaction, galerkinState, workspace, epsilon);
}

/**
Refines and computes light transport over all interactions of the given
toplevel element
*/
void
HierarchicalRefinementStrategy::refineInteractionsRecursive(
    const Scene *scene,
    const GalerkinElement *parentElement,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    // Interactions will only be replaced by lower level interactions. We try refinement
    // beginning at the lowest levels in the hierarchy and working upwards to
    // prevent already refined interactions from being tested for refinement
    // again
    for ( int i = 0;
          parentElement->getIrregularSubElements() != NULL && i < parentElement->getIrregularSubElements()->size();
          i++ ) {
        refineInteractionsRecursive(
            scene,
            ((GalerkinElement *)(parentElement->getIrregularSubElements()->get(i))),
            galerkinState,
            workspace,
            epsilon);
    }

    if ( parentElement->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            refineInteractionsRecursive(
                scene,
                ((GalerkinElement *)(parentElement->getRegularSubElements()[i])),
                galerkinState,
                workspace,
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
    const int numberOfInteractions = parentElement->getNumberOfInteractions();
    int writeIndex = 0;
    for ( int readIndex = 0; readIndex < parentElement->getNumberOfInteractions(); readIndex++ ) {
        Interaction *interaction = parentElement->getInteraction(readIndex);
        if ( readIndex < numberOfInteractions && refineInteraction(scene, interaction, galerkinState, workspace, epsilon) ) {
            Interaction::interactionDestroy(interaction);
        } else {
            if ( writeIndex != readIndex ) {
                parentElement->setInteraction(writeIndex, interaction);
            }
            writeIndex++;
        }
    }
    parentElement->truncateInteractions(writeIndex);
}

void
HierarchicalRefinementStrategy::refineInteractions(
    const Scene *scene,
    const GalerkinElement *parentElement,
    GalerkinState *galerkinState,
    double epsilon)
{
    prepareRefinementIterationState(galerkinState);
    RefinementWorkspace workspace(
        scene->getSceneQueryWorkspace(),
        galerkinState->formFactorWorkspace,
        galerkinState->scratchVisibilityWorkspace);
    refineInteractionsRecursive(scene, parentElement, galerkinState, &workspace, epsilon);
}
