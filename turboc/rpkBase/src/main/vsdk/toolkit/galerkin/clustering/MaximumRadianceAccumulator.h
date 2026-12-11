#ifndef MXMM_RDNC_ACCML
#define MXMM_RDNC_ACCML

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"

class MaximumRadianceAccumulator: public ClusterLeafOperation{
  private:
    ColorRgbMutable accumulatedRadiance;

  public:
    MaximumRadianceAccumulator();
    ~MaximumRadianceAccumulator();
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
    ColorRgbMutable getAccumulatedRadiance() const;
};

#endif
