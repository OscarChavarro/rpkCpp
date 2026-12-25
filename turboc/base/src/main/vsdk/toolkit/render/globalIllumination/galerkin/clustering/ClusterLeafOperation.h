#ifndef __CLUSTER_LEAF_OPERATION__
#define __CLUSTER_LEAF_OPERATION__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
class ClusterLeafOperation {
  public:
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    virtual void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon) = 0;
    virtual ~ClusterLeafOperation();
};

inline
ClusterLeafOperation::~ClusterLeafOperation() {
}

#endif
