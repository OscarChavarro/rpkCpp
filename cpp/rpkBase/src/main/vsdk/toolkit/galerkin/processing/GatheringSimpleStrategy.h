#ifndef __GATHERING_SIMPLE_STRATEGY__
#define __GATHERING_SIMPLE_STRATEGY__

#include "vsdk/toolkit/galerkin/processing/GatheringStrategy.h"

class GatheringSimpleStrategy final: public GatheringStrategy {
  private:
    static void patchUpdatePotential(const Patch *patch, const DirectPotentialTable *directPotentials, const GalerkinState *galerkinState);
    static void patchUpdateRadiance(Patch *patch, GalerkinState *galerkinState, FaceColorTable *faceColors, double epsilon);

    static void
    patchLazyCreateInteractions(
        const Scene *scene,
        const Patch *patch,
        const GalerkinState *galerkinState,
        double epsilon);

    static void
    patchGather(
        Patch *patch,
        const Scene *scene,
        GalerkinState *galerkinState,
        double epsilon);

  public:
    GatheringSimpleStrategy();
    ~GatheringSimpleStrategy() final;

    bool doGatheringIteration(const Scene *scene, GalerkinState *galerkinState, RendererConfiguration *renderOptions, double epsilon) final;
};

#endif
