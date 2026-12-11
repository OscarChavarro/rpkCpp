#ifndef __POWER_ACCUMULATOR__
#define __POWER_ACCUMULATOR__

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"

class PowerAccumulator final : public ClusterLeafOperation {
  private:
    double sourceRadiance[3];
    Vector3Dd samplePoint;
    double accumulatedRadiance[3];

  public:
    explicit
    PowerAccumulator(const ColorRgb &inSourceRadiance, Vector3Dd inSamplePoint);
    ~PowerAccumulator() final;
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) final;
    ColorRgb getAccumulatedRadiance() const;
};

#endif
