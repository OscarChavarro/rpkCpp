#ifndef __PROJECTED_AREA_ACCUMULATOR__
#define __PROJECTED_AREA_ACCUMULATOR__

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"

class ProjectedAreaAccumulator final : public ClusterLeafOperation {
  private:
    double totalProjectedArea;

  public:
    ProjectedAreaAccumulator();
    ~ProjectedAreaAccumulator() final;

    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) final;
    double getTotalProjectedArea() const;
};

#endif
