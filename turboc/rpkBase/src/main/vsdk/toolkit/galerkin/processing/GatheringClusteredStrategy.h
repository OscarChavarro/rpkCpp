#ifndef GTHRN_CLSTR_STRTG
#define GTHRN_CLSTR_STRTG

#include "vsdk/toolkit/galerkin/processing/GatheringStrategy.h"

class GatheringClusteredStrategy: public GatheringStrategy{
  private:
    static double updatePotential(GalerkinElement *cluster);
    static void updateClusterDirectPotential(GalerkinElement *element, double potential_increment);

  public:
    GatheringClusteredStrategy();
    ~GatheringClusteredStrategy();

    bool doGatheringIteration(const Scene *scene, GalerkinState *galerkinState, RenderOptions *renderOptions, double epsilon);
};

#endif
