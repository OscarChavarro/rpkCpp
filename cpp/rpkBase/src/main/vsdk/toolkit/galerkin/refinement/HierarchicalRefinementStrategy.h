#ifndef __HIERARCHICAL_REFINEMENT_STRATEGY__
#define __HIERARCHICAL_REFINEMENT_STRATEGY__

#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/galerkin/refinement/InteractionEvaluationCode.h"
#include "vsdk/toolkit/galerkin/refinement/RefinementWorkspace.h"

class ClusterTransportPlan;
class ElementSamples;

/**
Shaft culling stuff for hierarchical refinement
*/
class HierarchicalRefinementStrategy {
  private:
    static void prepareRefinementIterationState(GalerkinState *galerkinState);

    static void
    hierarchicRefinementCull(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        const GalerkinState *galerkinState,
        double epsilon);

    static void
    hierarchicRefinementUnCull(
        java::ArrayList<RpkGeometry *> **candidatesList,
        const GalerkinState *galerkinState);

    static double
    hierarchicRefinementColorToError(ColorRgb radiance);

    static double
    hierarchicRefinementLinkErrorThreshold(
        const Interaction *interaction,
        double receiverArea,
        const GalerkinState *galerkinState);

    static double
    hierarchicRefinementApproximationError(
        Interaction *interaction,
        ColorRgb srcRho,
        ColorRgb rcvRho,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static double
    sourceClusterRadianceVariationError(
        Interaction *interaction,
        ColorRgb rcvRho,
        double receiverArea,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static InteractionEvaluationCode
    hierarchicRefinementEvaluateInteraction(
        Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static void
    hierarchicRefinementComputeLightTransport(
        Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static int
    hierarchicRefinementCreateSubdivisionLink(
        const Scene *scene,
        const java::ArrayList<RpkGeometry *> *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        Interaction *interaction,
        const GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierarchicRefinementStoreInteraction(
        Interaction *interaction,
        const GalerkinState *galerkinState,
        RefinementWorkspace *workspace);

    static void regularSubDivide(GalerkinElement *element, RefinementWorkspace *workspace, double epsilon);

    static void
    refineOrForkSubInteraction(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    refineSubInteraction(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierarchicRefinementRegularSubdivideSource(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierarchicRefinementRegularSubdivideReceiver(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierarchicRefinementSubdivideSourceCluster(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierarchicRefinementSubdivideReceiverCluster(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static bool
    refineRecursive(
        const Scene *scene,
        java::ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static bool
    refineInteraction(
        const Scene *scene,
        Interaction *interaction,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    refineInteractionsRecursive(
        const Scene *scene,
        const GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static bool parallelRefinementSupported(const GalerkinState *galerkinState);
    static int numberOfRefinementThreads(const GalerkinState *galerkinState);

    static void
    collectRefinementItems(
        const GalerkinElement *parentElement,
        java::ArrayList<RefinementGroup> *groups,
        java::ArrayList<Interaction *> *items);

    static bool
    commitRefinementTask(
        const RefinementScheduler *scheduler,
        const RefinementTask *task,
        RefinementRecord *records,
        java::ArrayList<Interaction *> *transports,
        int *nextElementId);

    static void
    applyLightTransports(
        const java::ArrayList<Interaction *> *transports,
        GalerkinState *galerkinState,
        int numberOfThreads,
        double epsilon);

    template<class F>
    static void runWorkers(int numberOfThreads, const F &body);
    static int ownerOf(const GalerkinElement *element, int numberOfThreads);

    static void receiverLightTransport(
        const Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        const ClusterTransportPlan *plan,
        const java::ArrayList<ElementSamples> *samplePools,
        GalerkinState *galerkinState,
        double epsilon);
    static void planClusterTransport(
        const Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        int pool,
        java::ArrayList<ElementSamples> *samplePool,
        ClusterTransportPlan *plan,
        double epsilon);
    static void applyClusterLightTransports(
        const java::ArrayList<Interaction *> *transports,
        GalerkinState *galerkinState,
        int numberOfThreads,
        double epsilon);
    static void sourceLightTransport(const Interaction *interaction, const GalerkinState *galerkinState);

  public:
    static void
    refineInteractions(
        const Scene *scene,
        const GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        double epsilon);

    /**
    Same result as refineInteractions with Jacobi iterations, bit for bit, but
    the refinement and form factors of the interactions are computed by
    GalerkinState::numberOfThreads workers, and what they change (light
    transport, new interactions, element ids, warnings) is then committed in
    the serial order. Configurations whose refinement reads or writes shared
    scratch (non isotropic clustering, shaft culling, multi-resolution
    visibility) are refined serially
    */
    static void
    refineInteractionsInParallel(
        const Scene *scene,
        const GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        double epsilon);
};

#endif
