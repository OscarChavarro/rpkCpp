#ifndef __HIERARCHICAL_REFINE__
#define __HIERARCHICAL_REFINE__

#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/InteractionEvaluationCode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorkspace.h"

/**
Shaft culling stuff for hierarchical refinement

Serial Turbo C++ port: the cpp port's parallel Jacobi refinement
(refineInteractionsInParallel and the functions of its workers and commit:
regularSubDivide, refineOrForkSubInteraction, collectRefinementItems,
commitRefinementTask, applyLightTransports, planClusterTransport,
applyClusterLightTransports, runWorkers, ownerOf) is left out: Turbo C++ 3.0
under DOS has no threads
*/
class HierarchicalRefinementStrategy {
  private:
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void prepareRefinementIterationState(GalerkinState *galerkinStateRef);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`: valid during the call;
    /// never deleted here.
    static void
    hierarchicRefinementCull(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        BOOLEAN isClusteredGeometry,
        const GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    hierarchicRefinementUnCull(
        const GalerkinCandidateList **candidatesListRef,
        const GalerkinState *galerkinStateRef);

    static double
    hierRefClrTErrr(ColorRgb radiance);

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static double
    hierRefLinkErrrThrsh(
        const Interaction *interactionRef,
        double receiverArea,
        const GalerkinState *galerkinStateRef);

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static double
    hierRefApprxErrr(
        Interaction *interactionRef,
        ColorRgb srcRho,
        ColorRgb rcvRho,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static double
    srcClustRadnVrtnErrr(
        Interaction *interactionRef,
        ColorRgb rcvRho,
        double receiverArea,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static InteractionEvaluationCode
    hierRefEvalInter(
        Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `interactionRef`: kept in attribute `linkRef` (see its owner); never deleted here.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    hierRefCompLightTransp(
        Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `receiverElementRef`, `sourceElementRef`, `interactionRef`,
    /// `galerkinStateRef`, `workspaceRef`: valid during the call; never deleted here.
    static int
    hierRefCreateSubdivLink(
        const GalerkinCandidateList *candidatesListRef,
        GalerkinElement *receiverElementRef,
        GalerkinElement *sourceElementRef,
        Interaction *interactionRef,
        const GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    hierRefStoreInter(
        Interaction *interactionRef,
        const GalerkinState *galerkinStateRef);

    /// BORROW: `candidatesListRef`, `receiverElementRef`, `sourceElementRef`, `galerkinStateRef`,
    /// `workspaceRef`: valid during the call; never deleted here.
    static void
    refineSubInteraction(
        const GalerkinCandidateList *candidatesListRef,
        GalerkinElement *receiverElementRef,
        GalerkinElement *sourceElementRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierRefRegSbdvdSrc(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierRefRegSbdvdRecv(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierRefSbdvdSrcClust(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierRefSbdvdRecvClust(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `galerkinStateRef`, `workspaceRef`: valid during the call;
    /// never deleted here.
    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    static BOOLEAN
    refineRecursive(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call; never deleted here.
    static BOOLEAN
    refineInteraction(
        Interaction *interactionRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `parentElementRef`, `galerkinStateRef`, `workspaceRef`: valid during the call; never
    /// deleted here.
    static void
    refineInteractionsRecursive(
        const GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void receiverLightTransport(
        const Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);
    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void sourceLightTransport(const Interaction *interactionRef, const GalerkinState *galerkinStateRef);

  public:
    /// BORROW: `parentElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    refineInteractions(
        const GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        double epsilon);
};

#endif
