#ifndef __POWER_ACCUMULATOR__
#define __POWER_ACCUMULATOR__

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"

class PowerAccumulator: public ClusterLeafOperation{
  private:
    ColorRgbMutable sourceRadiance;
    Vector3Dd samplePoint;
    ColorRgbMutable accumulatedRadiance;

  public:
    explicit
    PowerAccumulator(ColorRgbMutable inSourceRadiance, Vector3Dd inSamplePoint);
    ~PowerAccumulator();
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
    ColorRgbMutable getAccumulatedRadiance() const;
};

#endif
