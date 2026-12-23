#ifndef __DISCONT_CLUSTER_RELINK_RES__
#define __DISCONT_CLUSTER_RELINK_RES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterLink.h"

class TriangleLink;

/** Private output of one cluster-link relink task, merged in input order. */
class ClusterRelinkResult {
  private:
    ArrayList<ClusterLink> clusters;
    ArrayList<TriangleLink *> triangles;
    const ClusterLink *kept;
    ClusterRelinkResult(const ClusterRelinkResult &);
    ClusterRelinkResult &operator=(const ClusterRelinkResult &);
  public:
    ClusterRelinkResult();
    ~ClusterRelinkResult();
    void addCluster(const ClusterLink &link);
    void addTriangle(TriangleLink *link);
    void keep(const ClusterLink *link);
    void mergeInto(ArrayList<ClusterLink> *output);
};

#endif
