#ifndef __MAXIMUM_RADIANCE_ACCUMULATOR__
#define __MAXIMUM_RADIANCE_ACCUMULATOR__

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"

class MaximumRadianceAccumulator final : public ClusterLeafOperation {
  private:
    double accumulatedRadiance[3];

  public:
    MaximumRadianceAccumulator();
    ~MaximumRadianceAccumulator() final;
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) final;
    ColorRgb getAccumulatedRadiance() const;
};

#endif
