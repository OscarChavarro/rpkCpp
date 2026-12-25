#ifndef __PROJECTED_AREA_ACCUMULATOR__
#define __PROJECTED_AREA_ACCUMULATOR__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class ProjectedAreaAccumulator : public ClusterLeafOperation {
  private:
    double totalProjectedArea;

  public:
    ProjectedAreaAccumulator();
    ~ProjectedAreaAccumulator();

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon);
    double getTotalProjectedArea() const;
};

#endif
