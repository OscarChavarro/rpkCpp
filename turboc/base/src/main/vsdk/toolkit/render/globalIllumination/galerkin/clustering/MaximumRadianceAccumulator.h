#ifndef __MAXIMUM_RADIANCE_ACCUM__
#define __MAXIMUM_RADIANCE_ACCUM__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class MaximumRadianceAccumulator : public ClusterLeafOperation {
  private:
    double accumulatedRadiance[3];

  public:
    MaximumRadianceAccumulator();
    ~MaximumRadianceAccumulator();
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
    ColorRgb getAccumulatedRadiance() const;
};

#endif
