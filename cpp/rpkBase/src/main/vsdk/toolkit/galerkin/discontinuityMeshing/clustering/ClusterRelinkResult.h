#ifndef __DISCONTINUITY_CLUSTER_RELINK_RESULT__
#define __DISCONTINUITY_CLUSTER_RELINK_RESULT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterLink.h"

class TriangleLink;

/** Private output of one cluster-link relink task, merged in input order. */
class ClusterRelinkResult {
  private:
    java::ArrayList<ClusterLink> clusters;
    java::ArrayList<TriangleLink *> triangles;
    const ClusterLink *kept;
    ClusterRelinkResult(const ClusterRelinkResult &);
    ClusterRelinkResult &operator=(const ClusterRelinkResult &);
  public:
    ClusterRelinkResult();
    ~ClusterRelinkResult();
    void addCluster(const ClusterLink &link);
    void addTriangle(TriangleLink *link);
    void keep(const ClusterLink *link);
    void mergeInto(java::ArrayList<ClusterLink> *output);
};

#endif
