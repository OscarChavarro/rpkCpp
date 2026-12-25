#ifndef __GATHERING_CLUSTERED_STRAT__
#define __GATHERING_CLUSTERED_STRAT__

#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

class GatheringClusteredStrategy : public GatheringStrategy {
  private:
    /// BORROW: `clusterRef`: valid during the call; never deleted here.
    static double updatePotential(GalerkinElement *clusterRef);
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static void updateClusterDirectPotential(GalerkinElement *elementRef, double potential_increment);

  public:
    GatheringClusteredStrategy();
    ~GatheringClusteredStrategy();

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    BOOLEAN doGatheringIteration(GalerkinState *galerkinStateRef, BOOLEAN directPotentialsUpdated, double epsilon);
};

#endif
