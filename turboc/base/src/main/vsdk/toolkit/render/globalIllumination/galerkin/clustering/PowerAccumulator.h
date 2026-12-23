#ifndef __POWER_ACCUMULATOR__
#define __POWER_ACCUMULATOR__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class PowerAccumulator : public ClusterLeafOperation {
  private:
    double sourceRadiance[3];
    Vector3Dd samplePoint;
    double accumulatedRadiance[3];

  public:
    explicit
    PowerAccumulator(const ColorRgb &inSourceRadiance, Vector3Dd inSamplePoint);
    ~PowerAccumulator();
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
    ColorRgb getAccumulatedRadiance() const;
};

#endif
