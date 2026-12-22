/**
Hierarchical refinement
*/

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include <cstdint>
#include <unistd.h>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/galerkin/clustering/ClusterTransportPlan.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/ElementSamples.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/galerkin/shaftCulling/Shaft.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

void
HierarchicalRefinementStrategy::prepareRefinementIterationState(GalerkinState *galerkinState) {
    const SceneRadiometry *radiometry = galerkinState->getSceneRadiometry();
    galerkinState->refinementMinimumArea =
        radiometry->getTotalArea() * galerkinState->relMinElemArea;
    galerkinState->refinementRadianceErrorThreshold =
        hierarchicRefinementColorToError(radiometry->getMaxSelfEmittedRadiance())
        * galerkinState->relLinkErrorThreshold;
    galerkinState->refinementPowerErrorThresholdNumerator =
        hierarchicRefinementColorToError(radiometry->getMaxSelfEmittedPower())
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
    java::ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    const GalerkinState *galerkinState,
    double epsilon)
{
    if ( *candidatesList == nullptr ) {
        return;
    }

    if ( galerkinState->shaftCullMode == GalerkinShaftCullMode::DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinState->shaftCullMode == GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING ) {
        Shaft shaft(scene->getFaceBounds());
        // Keep these temporaries alive during the full culling pass because Shaft
        // stores references used later in cullGeometry/doCulling.
        ConvexPolygon rcvPolygon;
        ConvexPolygon srcPolygon;
        AxisAlignedBoundingBox srcBounds = AxisAlignedBoundingBox::empty();
        AxisAlignedBoundingBox rcvBounds = AxisAlignedBoundingBox::empty();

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
            java::ArrayList<RpkGeometry*> *arr = new java::ArrayList<RpkGeometry*>();
            shaft.cullGeometry(scene->clusteredRootGeometry, arr, galerkinState->shaftCullStrategy, epsilon);
            *candidatesList = arr;
        } else {
            java::ArrayList<RpkGeometry*> *arr = new java::ArrayList<RpkGeometry*>();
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
    java::ArrayList<RpkGeometry *> **candidatesList,
    const GalerkinState *galerkinState)
{
    if ( galerkinState->shaftCullMode == GalerkinShaftCullMode::DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinState->shaftCullMode == GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING ) {
        Shaft::freeCandidateList(*candidatesList);
    }
}

/**
Link error estimation
*/

double
HierarchicalRefinementStrategy::hierarchicRefinementColorToError(ColorRgb radiance) {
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
HierarchicalRefinementStrategy::hierarchicRefinementLinkErrorThreshold(
    const Interaction *interaction,
    const double receiverArea,
    const GalerkinState *galerkinState) {
    double threshold = 0.0;

    switch ( galerkinState->errorNorm ) {
        case GalerkinErrorNorm::RADIANCE_ERROR:
            threshold = galerkinState->refinementRadianceErrorThreshold;
            break;
        case GalerkinErrorNorm::POWER_ERROR:
            threshold = galerkinState->refinementPowerErrorThresholdNumerator / (M_PI * receiverArea);
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierarchicRefinementEvaluateInteraction", "Invalid error norm");
    }

    // Weight the error with the potential of the receiver in case of view-potential
    // driven gathering (potential is used in a totally different way in shooting
    // algorithms). It is assumed that the average direct potential is about half
    // of the maximum direct potential. This way, about an equal precision is
    // obtained in the visible parts of the scene if importance is used
    // instead of weighting the error, we weight the threshold with the inverse
    if ( galerkinState->importanceDriven &&
         (galerkinState->isJacobi() ||
          galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL) ) {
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
HierarchicalRefinementStrategy::hierarchicRefinementApproximationError(
    Interaction *interaction,
    ColorRgb srcRho,
    ColorRgb rcvRho,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    ColorRgb error(0.0, 0.0, 0.0);
    ColorRgb srcRad(0.0, 0.0, 0.0);
    double approxError = 0.0;
    double approxError2;

    switch ( galerkinState->galerkinIterationMethod ) {
        case GalerkinIterationMethod::GAUSS_SEIDEL:
        case GalerkinIterationMethod::JACOBI:
        case GalerkinIterationMethod::PARALLEL_JACOBI:
            if ( interaction->getSourceElement()->isCluster()
              && interaction->getSourceElement() != interaction->getReceiverElement() ) {
                srcRad = ClusterTraversalStrategy::maxRadiance(interaction->getSourceElement(), galerkinState, epsilon);
            } else {
                srcRad = interaction->getSourceElement()->getRadiance()[0];
            }

            error = rcvRho.multiply(interaction->getDeltaK()).multiply(srcRad);
            error = error.absolute();
            approxError = hierarchicRefinementColorToError(error);
            break;

        case GalerkinIterationMethod::SOUTH_WELL:
            if ( interaction->getSourceElement()->isCluster()
              && interaction->getSourceElement() != interaction->getReceiverElement() ) {
                // Returns un-shot radiance for shooting
                srcRad = ClusterTraversalStrategy::sourceClusterRadiance(interaction, scratch, galerkinState, epsilon);
            } else {
                srcRad = interaction->getSourceElement()->getUnShotRadiance()[0];
            }

            error = rcvRho.multiply(interaction->getDeltaK()).multiply(srcRad);
            error = error.absolute();
            approxError = hierarchicRefinementColorToError(error);

            if ( galerkinState->importanceDriven && interaction->getReceiverElement()->isCluster() ) {
                // Make sure the interaction is also suited for transport of un-shot potential
                // from source to receiver. Note that it makes no sense to
                // subdivide receiver patches (potential is only used to help
                // choosing a radiance shooting patch
                approxError2 = (hierarchicRefinementColorToError(srcRho)
                                * interaction->getDeltaK() * interaction->getSourceElement()->getUnShotPotential());

                // Compare potential error w.r.t. maximum direct potential or importance
                // instead of self-emitted radiance or power
                switch ( galerkinState->errorNorm ) {
                    case GalerkinErrorNorm::RADIANCE_ERROR:
                        approxError2 *= hierarchicRefinementColorToError(
                            galerkinState->getSceneRadiometry()->getMaxSelfEmittedRadiance()) / galerkinState->getDirectPotentials()->getMaximumPotential();
                        break;
                    case GalerkinErrorNorm::POWER_ERROR:
                        approxError2 *= hierarchicRefinementColorToError(
                            galerkinState->getSceneRadiometry()->getMaxSelfEmittedPower()) / M_PI / galerkinState->getDirectPotentials()->getMaximumImportance();
                        break;
                }
                if ( approxError2 > approxError ) {
                    approxError = approxError2;
                }
            }
            break;

        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierarchicRefinementApproximationError", "Invalid iteration method");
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
HierarchicalRefinementStrategy::sourceClusterRadianceVariationError(
    Interaction *interaction,
    ColorRgb rcvRho,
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

    ColorRgb minimumSrcRad(0.0, 0.0, 0.0);
    ColorRgb maximumSrcRad(0.0, 0.0, 0.0);
    ColorRgb error(0.0, 0.0, 0.0);

    minimumSrcRad = ColorRgb(java::Double::MAX_VALUE, java::Double::MAX_VALUE, java::Double::MAX_VALUE);
    maximumSrcRad = ColorRgb(-java::Double::MAX_VALUE, -java::Double::MAX_VALUE, -java::Double::MAX_VALUE);
    for ( int i = 0; i < numberOfRcVertices; i++ ) {
        ColorRgb rad(0.0, 0.0, 0.0);
        rad = ClusterTraversalStrategy::clusterRadianceToSamplePoint(
                interaction->getSourceElement(), rcVertices[i], scratch, galerkinState, epsilon);
        minimumSrcRad = minimumSrcRad.minimum(rad);
        maximumSrcRad = maximumSrcRad.maximum(rad);
    }
    error = maximumSrcRad.subtract(minimumSrcRad);

    error = rcvRho.multiply(static_cast<double>(K / receiverArea)).multiply(error);
    error = error.absolute();
    return hierarchicRefinementColorToError(error);
}

InteractionEvaluationCode
HierarchicalRefinementStrategy::hierarchicRefinementEvaluateInteraction(
    Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    ColorRgb srcRho(0.0, 0.0, 0.0);
    ColorRgb rcvRho(0.0, 0.0, 0.0);
    double error;
    double threshold;
    double receiveArea;
    double minimumArea;
    InteractionEvaluationCode code;

    if ( !galerkinState->hierarchical ) {
        // Simply don't refine
        return InteractionEvaluationCode::ACCURATE_ENOUGH;
    }

    // Determine receiver area (projected visible area for a receiver cluster)
    // and reflectivity
    if ( interaction->getReceiverElement()->isCluster() ) {
        rcvRho = ColorRgb(1.0, 1.0, 1.0);
        receiveArea = ClusterTraversalStrategy::receiverArea(interaction, scratch, galerkinState, epsilon);
    } else {
        rcvRho = interaction->getReceiverElement()->getGalerkinState()->topLevelElement(interaction->getReceiverElement()->getPatch())->getRd();
        receiveArea = interaction->getReceiverElement()->getArea();
    }

    // Determine source reflectivity
    if ( interaction->getSourceElement()->isCluster() ) {
        srcRho = ColorRgb(1.0, 1.0, 1.0);
    } else {
        srcRho = interaction->getSourceElement()->getGalerkinState()->topLevelElement(interaction->getSourceElement()->getPatch())->getRd();
    }

    // Determine error estimate and error threshold
    threshold = hierarchicRefinementLinkErrorThreshold(interaction, receiveArea, galerkinState);
    error = hierarchicRefinementApproximationError(interaction, srcRho, rcvRho, scratch, galerkinState, epsilon);

    if ( interaction->getSourceElement()->isCluster()
         && error < threshold
         && galerkinState->clusteringStrategy != GalerkinClusteringStrategy::ISOTROPIC ) {
        error += sourceClusterRadianceVariationError(interaction, rcvRho, receiveArea, scratch, galerkinState, epsilon);
    }

    // Minimal element area for which subdivision is allowed
    minimumArea = galerkinState->refinementMinimumArea;

    code = InteractionEvaluationCode::ACCURATE_ENOUGH;
    if ( error > threshold ) {
        // A very simple but robust subdivision strategy: subdivide the
        // largest of the two elements in order to reduce the error
        if ( (!(interaction->getSourceElement()->isCluster()
            && (interaction->getSourceElement()->getFlags() & ElementFlags::IS_LIGHT_SOURCE_MASK)) )
            && (receiveArea > interaction->getSourceElement()->getArea()) ) {
            if ( receiveArea > minimumArea ) {
                if ( interaction->getReceiverElement()->isCluster() ) {
                    code = InteractionEvaluationCode::SUBDIVIDE_RECEIVER_CLUSTER;
                } else {
                    code = InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER;
                }
            }
        } else {
            if ( interaction->getSourceElement()->isCluster() ) {
                code = InteractionEvaluationCode::SUBDIVIDE_SOURCE_CLUSTER;
            } else if ( interaction->getSourceElement()->getArea() > minimumArea ) {
                code = InteractionEvaluationCode::REGULAR_SUBDIVIDE_SOURCE;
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
HierarchicalRefinementStrategy::hierarchicRefinementComputeLightTransport(
    Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    receiverLightTransport(interaction, scratch, nullptr, nullptr, galerkinState, epsilon);
    sourceLightTransport(interaction, galerkinState);
}

/**
The part of light transport that writes the receiver: the number of
effectively used radiance coefficients and the received radiance. It reads
only the source radiance (frozen during gathering). What the plan, when given,
holds is used instead of computing it (see planClusterTransport)
*/
void
HierarchicalRefinementStrategy::receiverLightTransport(
    const Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    const ClusterTransportPlan *plan,
    const java::ArrayList<ElementSamples> *samplePools,
    GalerkinState *galerkinState,
    double epsilon)
{
    // Update the number of effectively used radiance coefficients on the
    // receiver element
    int a = java::Math::min(interaction->getNumberOfBasisFunctionsOnReceiver(), interaction->getReceiverElement()->getBasisSize());
    int b = java::Math::min(interaction->getNumberOfBasisFunctionsOnSource(), interaction->getSourceElement()->getBasisSize());
    if ( a > interaction->getReceiverElement()->getBasisUsed() ) {
        interaction->getReceiverElement()->setBasisUsed(static_cast<char>(a));
    }

    ColorRgb *srcRad;
    ColorRgb *rcvRad;
    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        srcRad = interaction->getSourceElement()->getUnShotRadiance();
    } else {
        srcRad = interaction->getSourceElement()->getRadiance();
    }

    ColorRgb linkClusterRad(0.0, 0.0, 0.0);
    if ( interaction->getSourceElement()->isCluster() && interaction->getSourceElement() != interaction->getReceiverElement() ) {
        if ( plan != nullptr && plan->hasSourceRadiance() ) {
            linkClusterRad = plan->getSourceRadiance();
        } else {
            linkClusterRad = ClusterTraversalStrategy::sourceClusterRadiance(const_cast<Interaction *>(interaction), scratch, galerkinState, epsilon);
        }
        srcRad = &linkClusterRad;
    }

    if ( interaction->getReceiverElement()->isCluster() && interaction->getSourceElement() != interaction->getReceiverElement() ) {
        if ( plan != nullptr && plan->hasReceiverSamples() ) {
            ClusterTraversalStrategy::gatherRadianceFromSamples(
                const_cast<Interaction *>(interaction), srcRad, plan->getPixelArea(),
                ArrayListStorage::data(samplePools[plan->getPool()]) + plan->getFirstSample(), plan->getNumberOfSamples());
        } else {
            ClusterTraversalStrategy::gatherRadiance(const_cast<Interaction *>(interaction), srcRad, scratch, galerkinState, epsilon);
        }
    } else {
        rcvRad = interaction->getReceiverElement()->getReceivedRadiance();
        if ( interaction->getNumberOfBasisFunctionsOnReceiver() == 1 && interaction->getNumberOfBasisFunctionsOnSource() == 1 ) {
            rcvRad[0] = rcvRad[0].addScaled(interaction->getK()[0], srcRad[0]);
        } else {
            for ( int alpha = 0; alpha < a; alpha++ ) {
                for ( int beta = 0; beta < b; beta++ ) {
                    rcvRad[alpha] = rcvRad[alpha].addScaled(interaction->getK()[alpha * interaction->getNumberOfBasisFunctionsOnSource() + beta], srcRad[beta]);
                }
            }
        }
    }

    if ( galerkinState->importanceDriven && galerkinState->galerkinIterationMethod == GalerkinIterationMethod::SOUTH_WELL ) {
        double K = interaction->getK()[0];
        ColorRgb srcRho(0.0, 0.0, 0.0);
        if ( interaction->getSourceElement()->isCluster() ) {
            srcRho = ColorRgb(1.0, 1.0, 1.0);
        } else {
            srcRho = interaction->getSourceElement()->getGalerkinState()->topLevelElement(interaction->getSourceElement()->getPatch())->getRd();
        }
        GalerkinElement *potentialReceiver = interaction->getReceiverElement();
        potentialReceiver->setReceivedPotential(potentialReceiver->getReceivedPotential() +
            static_cast<double>(K * hierarchicRefinementColorToError(srcRho) * interaction->getSourceElement()->getUnShotPotential()));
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
    int b = java::Math::min(interaction->getNumberOfBasisFunctionsOnSource(), interaction->getSourceElement()->getBasisSize());
    if ( b > interaction->getSourceElement()->getBasisUsed() ) {
        interaction->getSourceElement()->setBasisUsed(static_cast<char>(b));
    }

    if ( galerkinState->importanceDriven ) {
        if ( galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ||
             galerkinState->isJacobi() ) {
            double K = interaction->getK()[0];
            ColorRgb rcvRho(0.0, 0.0, 0.0);
            if ( interaction->getReceiverElement()->isCluster() ) {
                rcvRho = ColorRgb(1.0, 1.0, 1.0);
            } else {
                rcvRho = interaction->getReceiverElement()->getGalerkinState()->topLevelElement(interaction->getReceiverElement()->getPatch())->getRd();
            }
            GalerkinElement *potentialReceiver = interaction->getSourceElement();
            potentialReceiver->setReceivedPotential(potentialReceiver->getReceivedPotential() +
                static_cast<double>(K * hierarchicRefinementColorToError(rcvRho) * interaction->getReceiverElement()->getPotential()));
        } else if ( galerkinState->galerkinIterationMethod != GalerkinIterationMethod::SOUTH_WELL ) {
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierarchicRefinementComputeLightTransport", "Did you introduce a new iteration method or so??");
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
HierarchicalRefinementStrategy::hierarchicRefinementCreateSubdivisionLink(
    const Scene *scene,
    const java::ArrayList<RpkGeometry *> *candidatesList,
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
        interaction->setNumberOfBasisFunctionsOnReceiver(1);
    } else {
        interaction->setNumberOfBasisFunctionsOnReceiver(receiverElement->getBasisSize());
    }

    if ( interaction->getSourceElement()->isCluster() ) {
        interaction->setNumberOfBasisFunctionsOnSource(1);
    } else {
        interaction->setNumberOfBasisFunctionsOnSource(sourceElement->getBasisSize());
    }

    const bool isSceneGeometry = (candidatesList == scene->geometryList);
    const bool isClusteredGeometry = (candidatesList == scene->clusteredGeometryList);
    FormFactorStrategy::computeAreaToAreaFormFactorVisibility(
        scene->getSceneQuery(),
        workspace->getSceneQueryWorkspace(),
        workspace->getFormFactorWorkspace(),
        candidatesList,
        isSceneGeometry,
        isClusteredGeometry,
        interaction,
        galerkinState,
        epsilon);

    // Warnings kept by a parallel worker become events, in their order
    RefinementRecord *record = workspace->getRecord();
    if ( record != nullptr ) {
        java::ArrayList<const GalerkinElement *> *pairs = record->getNodesTooClose();
        for ( long int i = 0; i + 1 < pairs->size(); i += 2 ) {
            record->getEvents()->add(RefinementEvent::nodesTooClose(pairs->get(i), pairs->get(i + 1)));
        }
        pairs->clear();
    }

    return interaction->getVisibility() != 0;
}

/**
Duplicates the INTERACTION data and stores it with the receivers interactions
if doing gathering and with the source for shooting
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementStoreInteraction(
    Interaction *interaction,
    const GalerkinState *galerkinState,
    RefinementWorkspace *workspace)
{
    RefinementRecord *record = workspace->getRecord();
    if ( record != nullptr ) {
        // Parallel Jacobi: counted, stored and transported over when committed
        record->getEvents()->add(RefinementEvent::newLink(Interaction::uncountedDuplicate(interaction)));
        return;
    }

    Interaction *newInteraction = Interaction::interactionDuplicate(interaction);

    if ( galerkinState->galerkinIterationMethod == GalerkinIterationMethod::SOUTH_WELL ) {
        interaction->getSourceElement()->addInteraction(newInteraction);
    } else {
        interaction->getReceiverElement()->addInteraction(newInteraction);
    }
}

/**
Regular subdivision of a surface element. Parallel Jacobi workers take the
shared lock (subdivision is idempotent, and the children only depend on the
frozen state of the parent) and record the event: the ids of new children are
0 until the commit gives them the ids of the serial order
*/
void
HierarchicalRefinementStrategy::regularSubDivide(GalerkinElement *element, RefinementWorkspace *workspace, double epsilon) {
    java::ReentrantLock *lock = workspace->getSubdivisionLock();
    if ( lock == nullptr ) {
        element->regularSubDivide(epsilon);
        return;
    }

    lock->lock();
    if ( element->getRegularSubElements() == nullptr ) {
        element->regularSubDivide(epsilon);
        for ( int i = 0; i < 4; i++ ) {
            element->getRegularSubElements()[i]->setId(0);
        }
    }
    lock->unlock();
    workspace->getRecord()->getEvents()->add(RefinementEvent::subdivision(element));
}

/**
Creates the interaction between the receiver and the source (sub-elements of
a refined interaction), refines it and, if it needs no further refinement,
stores it. A parallel Jacobi worker may instead leave it to another worker as
a new task: the FORK event keeps its place in the serial order
*/
void
HierarchicalRefinementStrategy::refineOrForkSubInteraction(
    const Scene *scene,
    java::ArrayList<RpkGeometry *> *candidatesList,
    GalerkinElement *receiverElement,
    GalerkinElement *sourceElement,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    RefinementScheduler *scheduler = workspace->getScheduler();
    if ( scheduler != nullptr && scheduler->wantsMoreTasks() ) {
        const long int task = scheduler->fork(new RefinementTask(receiverElement, sourceElement, candidatesList));
        workspace->getRecord()->getEvents()->add(RefinementEvent::fork(task));
        return;
    }
    refineSubInteraction(scene, candidatesList, receiverElement, sourceElement, galerkinState, workspace, epsilon);
}

void
HierarchicalRefinementStrategy::refineSubInteraction(
    const Scene *scene,
    java::ArrayList<RpkGeometry *> *candidatesList,
    GalerkinElement *receiverElement,
    GalerkinElement *sourceElement,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    Interaction *subInteraction = Interaction::createWork(galerkinState);

    java::ArrayList<RpkGeometry *> *candidates = candidatesList;
    if ( hierarchicRefinementCreateSubdivisionLink(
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
            workspace,
            epsilon) ) {
        hierarchicRefinementStoreInteraction(subInteraction, galerkinState, workspace);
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
HierarchicalRefinementStrategy::hierarchicRefinementRegularSubdivideSource(
    const Scene *scene,
    java::ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    java::ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    GalerkinElement *sourceElement = interaction->getSourceElement();
    GalerkinElement *receiverElement = interaction->getReceiverElement();

    regularSubDivide(sourceElement, workspace, epsilon);
    for ( int i = 0; i < 4; i++ ) {
        GalerkinElement *child = static_cast<GalerkinElement *>(sourceElement->getRegularSubElements()[i]);
        refineOrForkSubInteraction(scene, *candidatesList, receiverElement, child, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Same, but subdivides the receiver element
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementRegularSubdivideReceiver(
    const Scene *scene,
    java::ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    java::ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    GalerkinElement *sourceElement = interaction->getSourceElement();
    GalerkinElement *receiverElement = interaction->getReceiverElement();

    regularSubDivide(receiverElement, workspace, epsilon);
    for ( int i = 0; i < 4; i++ ) {
        GalerkinElement *child = static_cast<GalerkinElement *>(receiverElement->getRegularSubElements()[i]);
        refineOrForkSubInteraction(scene, *candidatesList, child, sourceElement, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Replace the interaction by interactions with the sub-clusters of the source,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementSubdivideSourceCluster(
    const Scene *scene,
    java::ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    java::ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    const GalerkinElement *sourceElement = interaction->getSourceElement();
    GalerkinElement *receiverElement = interaction->getReceiverElement();

    for ( int i = 0;
          sourceElement->getIrregularSubElements() != nullptr && i < sourceElement->getIrregularSubElements()->size();
          i++ ) {
        GalerkinElement *childElement = static_cast<GalerkinElement *>(sourceElement->getIrregularSubElements()->get(i));
        if ( !childElement->isCluster() ) {
            const Patch *thePatch = childElement->getPatch();
            if ( (receiverElement->isCluster()
              && receiverElement->getGeometry()->getBoundingBox().isBehindPlane(thePatch->getNormal(), thePatch->getPlaneConstant())) ||
                (!receiverElement->isCluster() && !receiverElement->getPatch()->facing(thePatch)) ) {
                continue;
            }
        }
        refineOrForkSubInteraction(scene, *candidatesList, receiverElement, childElement, galerkinState, workspace, epsilon);
    }

    hierarchicRefinementUnCull(candidatesList, galerkinState);
    *candidatesList = backup;
}

/**
Replace the interaction by interactions with the sub-clusters of the receiver,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementSubdivideReceiverCluster(
    const Scene *scene,
    java::ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    bool isClusteredGeometry,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    java::ArrayList<RpkGeometry *> *backup = *candidatesList;
    hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    GalerkinElement *sourceElement = interaction->getSourceElement();
    const GalerkinElement *receiverElement = interaction->getReceiverElement();

    for ( int i = 0;
          receiverElement->getIrregularSubElements() != nullptr && i < receiverElement->getIrregularSubElements()->size();
          i++ ) {
        GalerkinElement *child = static_cast<GalerkinElement *>(receiverElement->getIrregularSubElements()->get(i));
        if ( !child->isCluster() ) {
            const Patch *thePatch = child->getPatch();
            if ( (sourceElement->isCluster()
               && sourceElement->getGeometry()->getBoundingBox().isBehindPlane(thePatch->getNormal(), thePatch->getPlaneConstant())) ||
                (!sourceElement->isCluster() && !sourceElement->getPatch()->facing(thePatch)) ) {
                continue;
            }
        }
        refineOrForkSubInteraction(scene, *candidatesList, child, sourceElement, galerkinState, workspace, epsilon);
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
    java::ArrayList<RpkGeometry *> **candidatesList,
    Interaction *interaction,
    GalerkinState *galerkinState,
    RefinementWorkspace *workspace,
    double epsilon)
{
    bool refined = false;

    bool isClusteredGeometry = (*candidatesList == scene->clusteredGeometryList);
    switch ( hierarchicRefinementEvaluateInteraction(interaction, workspace->getScratchVisibilityWorkspace(), galerkinState, epsilon) ) {
        case InteractionEvaluationCode::ACCURATE_ENOUGH:
            // A parallel Jacobi worker leaves light transport to the commit
            if ( workspace->getRecord() == nullptr ) {
                hierarchicRefinementComputeLightTransport(interaction, workspace->getScratchVisibilityWorkspace(), galerkinState, epsilon);
            }
            refined = false;
            break;
        case InteractionEvaluationCode::REGULAR_SUBDIVIDE_SOURCE:
            hierarchicRefinementRegularSubdivideSource(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        case InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER:
            hierarchicRefinementRegularSubdivideReceiver(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        case InteractionEvaluationCode::SUBDIVIDE_SOURCE_CLUSTER:
            hierarchicRefinementSubdivideSourceCluster(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        case InteractionEvaluationCode::SUBDIVIDE_RECEIVER_CLUSTER:
            hierarchicRefinementSubdivideReceiverCluster(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
            refined = true;
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "refineRecursive", "Invalid result from hierarchicRefinementEvaluateInteraction()");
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
    java::ArrayList<RpkGeometry *> *candidateOccluderList = scene->clusteredGeometryList;

    if ( galerkinState->exactVisibility && interaction->getVisibility() == 255 ) {
        candidateOccluderList = nullptr;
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
          parentElement->getIrregularSubElements() != nullptr && i < parentElement->getIrregularSubElements()->size();
          i++ ) {
        refineInteractionsRecursive(
            scene,
            static_cast<GalerkinElement *>(parentElement->getIrregularSubElements()->get(i)),
            galerkinState,
            workspace,
            epsilon);
    }

    if ( parentElement->getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            refineInteractionsRecursive(
                scene,
                static_cast<GalerkinElement *>(parentElement->getRegularSubElements()[i]),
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
        galerkinState->scratchVisibilityWorkspace,
        nullptr,
        nullptr,
        nullptr);
    refineInteractionsRecursive(scene, parentElement, galerkinState, &workspace, epsilon);
}

/**
Parallel Jacobi refinement.
With Jacobi iterations, refinement only reads state frozen during the
iteration (radiance, potential, reflectivity, error thresholds), so the
refinement of each interaction is independent of the others, except for what
it changes: received radiance and potential (light transport), interaction
lists (new links), the regular subdivision of elements and their ids, the
shadow ray counters and the warnings. The workers refine and compute form
factors with their own scratch and record those changes; the commit then does
them in the order of the serial refinement (refineInteractionsRecursive), so
that every floating point sum and every list is the serial one.
Interactions are those of the element lists when the iteration starts, in the
serial post-order. Neither the serial refinement nor the commit visits the links
that an element's own refinement appends to its list (receiver kept, source
subdivided): their light transport was done when they were created.
*/

bool
HierarchicalRefinementStrategy::parallelRefinementSupported(const GalerkinState *galerkinState) {
    return (galerkinState->clusteringStrategy == GalerkinClusteringStrategy::ISOTROPIC
            || galerkinState->clusteringStrategy == GalerkinClusteringStrategy::Z_VISIBILITY)
        && galerkinState->shaftCullMode == GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING
        && !galerkinState->multiResolutionVisibility;
}

int
HierarchicalRefinementStrategy::numberOfRefinementThreads(const GalerkinState *galerkinState) {
    int threads = galerkinState->numberOfThreads;
    if ( threads <= 0 ) {
        threads = static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
    }
    return threads < 1 ? 1 : threads;
}

/**
Collects, in the order of refineInteractionsRecursive, the elements having
interactions and their interactions
*/
void
HierarchicalRefinementStrategy::collectRefinementItems(
    const GalerkinElement *parentElement,
    java::ArrayList<RefinementGroup> *groups,
    java::ArrayList<Interaction *> *items)
{
    for ( int i = 0;
          parentElement->getIrregularSubElements() != nullptr && i < parentElement->getIrregularSubElements()->size();
          i++ ) {
        collectRefinementItems(
            static_cast<GalerkinElement *>(parentElement->getIrregularSubElements()->get(i)), groups, items);
    }

    if ( parentElement->getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            collectRefinementItems(
                static_cast<GalerkinElement *>(parentElement->getRegularSubElements()[i]), groups, items);
        }
    }

    const int numberOfInteractions = parentElement->getNumberOfInteractions();
    if ( numberOfInteractions > 0 ) {
        groups->add(RefinementGroup(parentElement, items->size(), numberOfInteractions));
        for ( int i = 0; i < numberOfInteractions; i++ ) {
            items->add(parentElement->getInteraction(i));
        }
    }
}

/**
Runs body(w) for w = 0 .. numberOfThreads - 1, each in its own thread, and
waits for all
*/
template<class F>
void
HierarchicalRefinementStrategy::runWorkers(int numberOfThreads, const F &body) {
    java::ArrayList<java::Runnable *> tasks;
    java::ArrayList<java::Thread *> threads;
    for ( int w = 0; w < numberOfThreads; w++ ) {
        tasks.add(new java::Runnable([&body, w]() { body(w); }));
        threads.add(new java::Thread(tasks.get(w)));
    }
    for ( int w = 0; w < numberOfThreads; w++ ) {
        threads.get(w)->start();
    }
    for ( int w = 0; w < numberOfThreads; w++ ) {
        threads.get(w)->join();
        delete threads.get(w);
        delete tasks.get(w);
    }
}

/**
Worker owning the light transport writes of an element
*/
int
HierarchicalRefinementStrategy::ownerOf(const GalerkinElement *element, int numberOfThreads) {
    unsigned long long x = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(element)) >> 4;
    x *= 0x9E3779B97F4A7C15ULL;
    return static_cast<int>((x >> 32) % static_cast<unsigned long long>(numberOfThreads));
}

/**
Light transport over the interactions, as if done one after the other in
their order. Each element gets its sums in that order: the interactions are
partitioned by the element written (receiver, then in a second pass source),
keeping their order inside each part, and each part goes to one worker.
With a clustering strategy other than isotropic, light transport to a receiver
cluster writes the surface elements in it, which other receivers (the clusters
containing it, or contained in it) write too, so it is done serially, with the
solver's scratch visibility workspace; with Z-visibility, its renderings are
made ahead in parallel (applyClusterLightTransports).
*/
void
HierarchicalRefinementStrategy::applyLightTransports(
    const java::ArrayList<Interaction *> *transports,
    GalerkinState *galerkinState,
    int numberOfThreads,
    double epsilon)
{
    const long int n = transports->size();
    if ( numberOfThreads > 1 && galerkinState->clusteringStrategy == GalerkinClusteringStrategy::Z_VISIBILITY ) {
        applyClusterLightTransports(transports, galerkinState, numberOfThreads, epsilon);
        return;
    }
    if ( numberOfThreads <= 1 || n < 4096 || galerkinState->clusteringStrategy != GalerkinClusteringStrategy::ISOTROPIC ) {
        for ( long int i = 0; i < n; i++ ) {
            hierarchicRefinementComputeLightTransport(transports->get(i), galerkinState->scratchVisibilityWorkspace, galerkinState, epsilon);
        }
        return;
    }

    // parts[slice * W + owner]: indices of the slice's interactions, in order
    const int W = numberOfThreads;
    java::ArrayList<java::ArrayList<int> *> receiverParts;
    java::ArrayList<java::ArrayList<int> *> sourceParts;
    for ( long int i = 0; i < static_cast<long int>(W) * W; i++ ) {
        receiverParts.add(new java::ArrayList<int>());
        sourceParts.add(new java::ArrayList<int>());
    }
    const long int sliceSize = (n + W - 1) / W;
    runWorkers(W, [&](int slice) {
        const long int first = slice * sliceSize;
        const long int end = java::Math::min(first + sliceSize, n);
        for ( long int i = first; i < end; i++ ) {
            const Interaction *interaction = transports->get(i);
            receiverParts.get(static_cast<long int>(slice) * W + ownerOf(interaction->getReceiverElement(), W))->add(static_cast<int>(i));
            sourceParts.get(static_cast<long int>(slice) * W + ownerOf(interaction->getSourceElement(), W))->add(static_cast<int>(i));
        }
    });
    runWorkers(W, [&](int owner) {
        for ( int slice = 0; slice < W; slice++ ) {
            const java::ArrayList<int> *part = receiverParts.get(static_cast<long int>(slice) * W + owner);
            for ( long int k = 0; k < part->size(); k++ ) {
                receiverLightTransport(transports->get(part->get(k)), nullptr, nullptr, nullptr, galerkinState, epsilon);
            }
        }
    });
    runWorkers(W, [&](int owner) {
        for ( int slice = 0; slice < W; slice++ ) {
            const java::ArrayList<int> *part = sourceParts.get(static_cast<long int>(slice) * W + owner);
            for ( long int k = 0; k < part->size(); k++ ) {
                sourceLightTransport(transports->get(part->get(k)), galerkinState);
            }
        }
    });
    for ( long int i = 0; i < receiverParts.size(); i++ ) {
        delete receiverParts.get(i);
        delete sourceParts.get(i);
    }
}

/**
Computes ahead, in the plan, what the light transport over the interaction
takes from the scratch visibility renderer (Z-visibility clustering): the
radiance of a source cluster and the samples of a receiver cluster seen from
outside. It reads only state frozen during the iteration
*/
void
HierarchicalRefinementStrategy::planClusterTransport(
    const Interaction *interaction,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    int pool,
    java::ArrayList<ElementSamples> *samplePool,
    ClusterTransportPlan *plan,
    double epsilon)
{
    Interaction *link = const_cast<Interaction *>(interaction);
    if ( interaction->getSourceElement() == interaction->getReceiverElement() ) {
        return;
    }
    if ( interaction->getSourceElement()->isCluster() ) {
        plan->setSourceRadiance(ClusterTraversalStrategy::sourceClusterRadiance(link, scratch, galerkinState, epsilon));
    }
    double pixelArea;
    if ( interaction->getReceiverElement()->isCluster()
      && ClusterTraversalStrategy::receiverSamples(link, scratch, galerkinState, &pixelArea, epsilon) ) {
        const java::ArrayList<ElementSamples> &visible = scratch->getVisibleElements();
        plan->setReceiverSamples(pixelArea, pool, samplePool->size(), visible.size());
        for ( long int i = 0; i < visible.size(); i++ ) {
            samplePool->add(visible.get(i));
        }
    }
}

/**
Light transport over the interactions with Z-visibility clustering, as if
done one after the other in their order. In batches, the workers first render
what each interaction needs into their own scratch visibility workspaces
(planClusterTransport); then the transport sums are done serially, in order,
from those plans
*/
void
HierarchicalRefinementStrategy::applyClusterLightTransports(
    const java::ArrayList<Interaction *> *transports,
    GalerkinState *galerkinState,
    int numberOfThreads,
    double epsilon)
{
    const long int n = transports->size();
    const long int batchSize = 16384;
    ScratchVisibilityWorkspace **workspaces = new ScratchVisibilityWorkspace *[numberOfThreads];
    // The samples the plans of each worker count; cleared, keeping their
    // storage, from one batch to the next
    java::ArrayList<ElementSamples> *samplePools = new java::ArrayList<ElementSamples>[numberOfThreads];
    for ( int w = 0; w < numberOfThreads; w++ ) {
        workspaces[w] = new ScratchVisibilityWorkspace(galerkinState->scratchFrameBufferSize);
    }
    for ( long int first = 0; first < n; first += batchSize ) {
        const long int end = java::Math::min(first + batchSize, n);
        ClusterTransportPlan *plans = new ClusterTransportPlan[end - first];
        java::AtomicLong next(first);
        runWorkers(numberOfThreads, [&](int w) {
            samplePools[w].clear();
            for ( long int i = next.getAndAdd(1); i < end; i = next.getAndAdd(1) ) {
                planClusterTransport(transports->get(i), workspaces[w], galerkinState, w, &samplePools[w], &plans[i - first], epsilon);
            }
        });
        for ( long int i = first; i < end; i++ ) {
            receiverLightTransport(
                transports->get(i), galerkinState->scratchVisibilityWorkspace, &plans[i - first], samplePools, galerkinState, epsilon);
            sourceLightTransport(transports->get(i), galerkinState);
        }
        delete[] plans;
    }
    for ( int w = 0; w < numberOfThreads; w++ ) {
        delete workspaces[w];
    }
    delete[] workspaces;
    delete[] samplePools;
}

/**
Does what the refinement task recorded, in its order: ids for new children,
warnings, counting and storing each new link with its receiver, and the events
of the tasks it forked, where it forked them. The interactions to transport
light over (new links, and the interaction itself when it was not refined)
are appended to transports, in the serial order.
@return true when the task was a top-level interaction that was refined, so
that it is to be destroyed
*/
bool
HierarchicalRefinementStrategy::commitRefinementTask(
    const RefinementScheduler *scheduler,
    const RefinementTask *task,
    RefinementRecord *records,
    java::ArrayList<Interaction *> *transports,
    int *nextElementId)
{
    const java::ArrayList<RefinementEvent> *events = records[task->getWorker()].getEvents();

    for ( long int i = task->getFirstEvent(); i < task->getEndEvent(); i++ ) {
        const RefinementEvent event = events->get(i);
        switch ( event.getKind() ) {
            case RefinementEvent::SUBDIVISION: {
                RpkElement **children = event.getReceiver()->getRegularSubElements();
                for ( int j = 0; j < 4; j++ ) {
                    if ( children[j]->getId() == 0 ) {
                        children[j]->setId((*nextElementId)++);
                    }
                }
                break;
            }
            case RefinementEvent::NODES_TOO_CLOSE:
                FormFactorStrategy::reportNodesTooClose(event.getReceiver(), event.getSource());
                break;
            case RefinementEvent::LINK: {
                Interaction *link = event.getLink();
                Interaction::countCreated(link);
                transports->add(link);
                link->getReceiverElement()->addInteraction(link);
                break;
            }
            case RefinementEvent::FORK:
                commitRefinementTask(scheduler, scheduler->getForked(event.getTask()), records, transports, nextElementId);
                break;
        }
    }

    if ( task->getInteraction() != nullptr && !task->isRefined() ) {
        transports->add(task->getInteraction());
    }
    return task->isRefined();
}

void
HierarchicalRefinementStrategy::refineInteractionsInParallel(
    const Scene *scene,
    const GalerkinElement *parentElement,
    GalerkinState *galerkinState,
    double epsilon)
{
    if ( !parallelRefinementSupported(galerkinState) ) {
        if ( galerkinState->iterationNumber <= 1 ) {
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::WARNING, "refineInteractionsInParallel",
                "Parallel Jacobi needs isotropic or Z-visibility clustering, no shaft culling "
                "and no multi-resolution visibility: refining serially");
        }
        refineInteractions(scene, parentElement, galerkinState, epsilon);
        return;
    }

    prepareRefinementIterationState(galerkinState);

    // The interactions of the element lists are the items, in the serial order
    const int numberOfThreads = numberOfRefinementThreads(galerkinState);
    java::ArrayList<RefinementGroup> groups;
    java::ArrayList<Interaction *> items;
    collectRefinementItems(parentElement, &groups, &items);
    java::ArrayList<RefinementTask *> *itemTasks = new java::ArrayList<RefinementTask *>();
    itemTasks->ensureCapacity(items.size());
    for ( long int i = 0; i < items.size(); i++ ) {
        itemTasks->add(new RefinementTask(items.get(i)));
    }
    const long int chunk = java::Math::max(1L, java::Math::min(64L, items.size() / (8L * numberOfThreads)));
    RefinementScheduler scheduler(itemTasks, chunk, 4L * numberOfThreads);

    // Phase 1: workers refine the items, and the sub-interactions subdivisions fork
    const int firstNewElementId = GalerkinElement::getNumberOfElements() + 1;
    java::ReentrantLock subdivisionLock;
    RefinementRecord *records = new RefinementRecord[numberOfThreads];
    RenderRayStatistics *shadowStatistics = new RenderRayStatistics[numberOfThreads];
    runWorkers(numberOfThreads, [&](int w) {
        SceneQueryWorkspace sceneQueryWorkspace(*scene->getSceneQuery());
        FormFactorWorkspace formFactorWorkspace(&shadowStatistics[w]);
        formFactorWorkspace.setDeferredNodesTooClose(records[w].getNodesTooClose());
        ScratchVisibilityWorkspace *scratchVisibilityWorkspace = nullptr;
        if ( galerkinState->clusteringStrategy == GalerkinClusteringStrategy::Z_VISIBILITY ) {
            scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinState->scratchFrameBufferSize);
        }
        RefinementWorkspace workspace(
            &sceneQueryWorkspace,
            &formFactorWorkspace,
            scratchVisibilityWorkspace,
            &records[w],
            &subdivisionLock,
            &scheduler);
        java::ArrayList<RefinementEvent> *events = records[w].getEvents();
        try {
            long int first;
            long int end;
            scheduler.startItems();
            while ( scheduler.takeItems(&first, &end) ) {
                for ( long int i = first; i < end; i++ ) {
                    RefinementTask *task = scheduler.getItem(i);
                    const long int firstEvent = events->size();
                    const bool refined = refineInteraction(scene, task->getInteraction(), galerkinState, &workspace, epsilon);
                    task->setResult(w, firstEvent, events->size(), refined);
                }
            }
            scheduler.done();
            for ( RefinementTask *task = scheduler.takeForked(); task != nullptr; task = scheduler.takeForked() ) {
                const long int firstEvent = events->size();
                refineSubInteraction(
                    scene,
                    task->getCandidatesList(),
                    task->getReceiver(),
                    task->getSource(),
                    galerkinState,
                    &workspace,
                    epsilon);
                task->setResult(w, firstEvent, events->size(), false);
                scheduler.done();
            }
        } catch ( ... ) {
            scheduler.fail();
        }
        delete scratchVisibilityWorkspace;
    });
    for ( int w = 0; w < numberOfThreads; w++ ) {
        galerkinState->getShadowStatistics()->add(shadowStatistics[w]);
    }
    delete[] shadowStatistics;
    if ( scheduler.hasFailed() ) {
        delete[] records;
        Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "refineInteractionsInParallel", "A refinement worker failed");
    }

    // Phase 2: commit in the serial order; light transport is collected, in
    // that order, and done at the end (in parallel, keeping each element's order)
    java::ArrayList<Interaction *> transports;
    int nextElementId = firstNewElementId;
    for ( long int g = 0; g < groups.size(); g++ ) {
        const RefinementGroup &group = groups.get(g);
        const GalerkinElement *element = group.getElement();
        int writeIndex = 0;
        for ( int readIndex = 0; readIndex < element->getNumberOfInteractions(); readIndex++ ) {
            Interaction *interaction = element->getInteraction(readIndex);
            // A link appended by this element's refinement (readIndex beyond the
            // items) is kept: its light transport was collected when committed
            bool refined = false;
            if ( readIndex < group.getNumberOfItems() ) {
                refined = commitRefinementTask(
                    &scheduler, scheduler.getItem(group.getFirstItem() + readIndex), records, &transports, &nextElementId);
            }
            if ( refined ) {
                Interaction::interactionDestroy(interaction);
            } else {
                if ( writeIndex != readIndex ) {
                    element->setInteraction(writeIndex, interaction);
                }
                writeIndex++;
            }
        }
        element->truncateInteractions(writeIndex);
    }
    delete[] records;
    applyLightTransports(&transports, galerkinState, numberOfThreads, epsilon);

    if ( nextElementId != GalerkinElement::getNumberOfElements() + 1 ) {
        Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "refineInteractionsInParallel", "Element ids out of the serial order");
    }
}
