#ifndef __ORIENTED_GATHERER__
#define __ORIENTED_GATHERER__

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"
class OrientedGatherer final : public ClusterLeafOperation {
  private:
    Interaction *link;
    ColorRgb *sourceRadiance;

  public:
    OrientedGatherer(Interaction *inLink, ColorRgb *inSourceRadiance);
    ~OrientedGatherer() final;

    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) final;
};

#endif
