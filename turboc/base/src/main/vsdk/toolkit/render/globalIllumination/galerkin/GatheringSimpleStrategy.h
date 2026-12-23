#ifndef __GATHERING_SIMPLE_STRATEGY__
#define __GATHERING_SIMPLE_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

class GatheringSimpleStrategy: public GatheringStrategy {
  private:
    static void patchUpdatePotential(int patch, const GalerkinDirectPotentials *directPotentials, const GalerkinState *galerkinState);
    static void patchUpdateRadiance(int patch, GalerkinState *galerkinState, double epsilon);

    static void
    patchLazyCreateInteractions(
        int patch,
        const GalerkinState *galerkinState,
        double epsilon);

    static void
    patchGather(
        int patch,
        GalerkinState *galerkinState,
        double epsilon);

  public:
    GatheringSimpleStrategy();
    ~GatheringSimpleStrategy();

    BOOLEAN doGatheringIteration(GalerkinState *galerkinState, BOOLEAN directPotentialsUpdated, double epsilon);
};

#endif
