#ifndef __ORIENTED_GATHERER__
#define __ORIENTED_GATHERER__

#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"
class OrientedGatherer: public ClusterLeafOperation{
  private:
    Interaction *link;
    ColorRgbMutable *sourceRadiance;

  public:
    OrientedGatherer(Interaction *inLink, ColorRgbMutable *inSourceRadiance);
    ~OrientedGatherer();

    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
};

#endif
