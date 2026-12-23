#ifndef __CLUSTER_LEAF_OPERATION__
#define __CLUSTER_LEAF_OPERATION__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
class ClusterLeafOperation {
  public:
    virtual void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) = 0;
    virtual ~ClusterLeafOperation();
};

inline
ClusterLeafOperation::~ClusterLeafOperation() {
}

#endif
