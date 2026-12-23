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
    static void prepareRefinementIterationState(GalerkinState *galerkinState);

    static void
    hierarchicRefinementCull(
        const GalerkinCandidateList **candidatesList,
        Interaction *interaction,
        BOOLEAN isClusteredGeometry,
        const GalerkinState *galerkinState,
        double epsilon);

    static void
    hierarchicRefinementUnCull(
        const GalerkinCandidateList **candidatesList,
        const GalerkinState *galerkinState);

    static double
    hierRefClrTErrr(ColorRgb radiance);

    static double
    hierRefLinkErrrThrsh(
        const Interaction *interaction,
        double receiverArea,
        const GalerkinState *galerkinState);

    static double
    hierRefApprxErrr(
        Interaction *interaction,
        ColorRgb srcRho,
        ColorRgb rcvRho,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static double
    srcClustRadnVrtnErrr(
        Interaction *interaction,
        ColorRgb rcvRho,
        double receiverArea,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static InteractionEvaluationCode
    hierRefEvalInter(
        Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static void
    hierRefCompLightTransp(
        Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static int
    hierRefCreateSubdivLink(
        const GalerkinCandidateList *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        Interaction *interaction,
        const GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefStoreInter(
        Interaction *interaction,
        const GalerkinState *galerkinState);

    static void
    refineSubInteraction(
        const GalerkinCandidateList *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefRegSbdvdSrc(
        const GalerkinCandidateList **candidatesList,
        Interaction *interaction,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefRegSbdvdRecv(
        const GalerkinCandidateList **candidatesList,
        Interaction *interaction,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefSbdvdSrcClust(
        const GalerkinCandidateList **candidatesList,
        Interaction *interaction,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefSbdvdRecvClust(
        const GalerkinCandidateList **candidatesList,
        Interaction *interaction,
        BOOLEAN isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static BOOLEAN
    refineRecursive(
        const GalerkinCandidateList **candidatesList,
        Interaction *interaction,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static BOOLEAN
    refineInteraction(
        Interaction *interaction,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    refineInteractionsRecursive(
        const GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void receiverLightTransport(
        const Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);
    static void sourceLightTransport(const Interaction *interaction, const GalerkinState *galerkinState);

  public:
    static void
    refineInteractions(
        const GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        double epsilon);
};

#endif
