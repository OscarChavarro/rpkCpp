#ifndef __ORIENTED_GATHERER__
#define __ORIENTED_GATHERER__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"
class OrientedGatherer : public ClusterLeafOperation {
  private:
    Interaction *link;
    ColorRgb *sourceRadiance;

  public:
    OrientedGatherer(Interaction *inLink, ColorRgb *inSourceRadiance);
    ~OrientedGatherer();

    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
};

#endif
