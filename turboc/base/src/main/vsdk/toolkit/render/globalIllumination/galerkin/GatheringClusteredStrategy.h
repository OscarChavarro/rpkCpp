#ifndef __GATHERING_CLUSTERED_STRAT__
#define __GATHERING_CLUSTERED_STRAT__

#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

class GatheringClusteredStrategy : public GatheringStrategy {
  private:
    static double updatePotential(GalerkinElement *cluster);
    static void updateClusterDirectPotential(GalerkinElement *element, double potential_increment);

  public:
    GatheringClusteredStrategy();
    ~GatheringClusteredStrategy();

    BOOLEAN doGatheringIteration(GalerkinState *galerkinState, BOOLEAN directPotentialsUpdated, double epsilon);
};

#endif
