#ifndef __HIERARCHICAL_REFINE__
#define __HIERARCHICAL_REFINE__

#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/galerkin/refinement/InteractionEvaluationCode.h"
#include "vsdk/toolkit/galerkin/refinement/RefinementWorkspace.h"

/**
Shaft culling stuff for hierarchical refinement
*/
class HierarchicalRefinementStrategy {
  private:
    static void
    prepareRefinementIterationState(GalerkinState *galerkinState);

    static void
    hierarchicRefinementCull(
        const Scene *scene,
        ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        const GalerkinState *galerkinState,
        double epsilon);

    static void
    hierarchicRefinementUnCull(
        ArrayList<RpkGeometry *> **candidatesList,
        const GalerkinState *galerkinState);

    static double
    hierRefClrTErrr(ColorRgbMutable radiance);

    static double
    hierRefLinkErrrThrsh(
        const Interaction *interaction,
        double receiverArea,
        const GalerkinState *galerkinState);

    static double
    hierRefApprxErrr(
        Interaction *interaction,
        ColorRgbMutable srcRho,
        ColorRgbMutable rcvRho,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);

    static double
    srcClustRadnVrtnErrr(
        Interaction *interaction,
        ColorRgbMutable rcvRho,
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
        const Scene *scene,
        const ArrayList<RpkGeometry *> *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        Interaction *interaction,
        const GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefStoreInter(Interaction *interaction, const GalerkinState *galerkinState);

    static void
    refineSubInteraction(
        const Scene *scene,
        ArrayList<RpkGeometry *> *candidatesList,
        GalerkinElement *receiverElement,
        GalerkinElement *sourceElement,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefRegSbdvdSrc(
        const Scene *scene,
        ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefRegSbdvdRecv(
        const Scene *scene,
        ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefSbdvdSrcClust(
        const Scene *scene,
        ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static void
    hierRefSbdvdRecvClust(
        const Scene *scene,
        ArrayList<RpkGeometry *> **candidatesList,
        Interaction *interaction,
        bool isClusteredGeometry,
        GalerkinState *galerkinState,
        RefinementWorkspace *workspace,
        double epsilon);

    static bool
    refineRecursive(
        const Scene *scene,
        ArrayList<RpkGeometry *> **candidatesList,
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

    static void receiverLightTransport(
        const Interaction *interaction,
        ScratchVisibilityWorkspace *scratch,
        GalerkinState *galerkinState,
        double epsilon);
    static void sourceLightTransport(const Interaction *interaction, const GalerkinState *galerkinState);

  public:
    static void
    refineInteractions(
        const Scene *scene,
        const GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        double epsilon);
};

#endif
