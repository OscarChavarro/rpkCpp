#ifndef __GATHERING_SIMPLE_STRATEGY__
#define __GATHERING_SIMPLE_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

class GatheringSimpleStrategy: public GatheringStrategy {
  private:
    /// BORROW: `directPotentialsRef`, `galerkinStateRef`: valid during the call; never deleted
    /// here.
    static void patchUpdatePotential(int patch, const GalerkinDirectPotentials *directPotentialsRef, const GalerkinState *galerkinStateRef);
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void patchUpdateRadiance(int patch, GalerkinState *galerkinStateRef, double epsilon);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void
    patchLazyCreateInteractions(
        int patch,
        const GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void
    patchGather(
        int patch,
        GalerkinState *galerkinStateRef,
        double epsilon);

  public:
    GatheringSimpleStrategy();
    ~GatheringSimpleStrategy();

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    BOOLEAN doGatheringIteration(GalerkinState *galerkinStateRef, BOOLEAN directPotentialsUpdated, double epsilon);
};

#endif
