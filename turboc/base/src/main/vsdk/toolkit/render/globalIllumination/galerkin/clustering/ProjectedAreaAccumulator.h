#ifndef __PROJECTED_AREA_ACCUMULATOR__
#define __PROJECTED_AREA_ACCUMULATOR__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class ProjectedAreaAccumulator : public ClusterLeafOperation {
  private:
    double totalProjectedArea;

  public:
    ProjectedAreaAccumulator();
    ~ProjectedAreaAccumulator();

    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
    double getTotalProjectedArea() const;
};

#endif
