#ifndef __MAXIMUM_RADIANCE_ACCUM__
#define __MAXIMUM_RADIANCE_ACCUM__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class MaximumRadianceAccumulator : public ClusterLeafOperation {
  private:
    double accumulatedRadiance[3];

  public:
    MaximumRadianceAccumulator();
    ~MaximumRadianceAccumulator();
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon);
    ColorRgb getAccumulatedRadiance() const;
};

#endif
