#ifndef __CLUSTER_LEAF_VISITOR__
#define __CLUSTER_LEAF_VISITOR__

#include "vsdk/toolkit/galerkin/GalerkinElement.h"
class ClusterLeafVisitor {
  public:
    virtual void visit(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) = 0;
    virtual ~ClusterLeafVisitor();
};

inline
ClusterLeafVisitor::~ClusterLeafVisitor() {
}

#endif
