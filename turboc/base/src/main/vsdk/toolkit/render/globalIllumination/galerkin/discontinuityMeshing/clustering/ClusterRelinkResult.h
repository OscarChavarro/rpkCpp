#ifndef __DISCONT_CLUSTER_RELINK_RES__
#define __DISCONT_CLUSTER_RELINK_RES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterLink.h"

class TriangleLink;

/** Private output of one cluster-link relink task, merged in input order. */
class ClusterRelinkResult {
  private:
    ArrayList<ClusterLink> clusters;
    /// OWN: given to their receivers by `mergeInto`; the ones left are deleted in the destructor.
    ArrayList<TriangleLink *> triangles;
    /// BORROW: link in the `clusterLinks` of the solver; valid until the results are merged; never
    /// deleted here.
    const ClusterLink *keptRef;
    ClusterRelinkResult(const ClusterRelinkResult &);
    ClusterRelinkResult &operator=(const ClusterRelinkResult &);
  public:
    ClusterRelinkResult();
    ~ClusterRelinkResult();
    void addCluster(const ClusterLink &link);
    /// OWN: `link`: ownership passes to this result, until `mergeInto` gives it to its receiver.
    void addTriangle(TriangleLink *link);
    /// BORROW: `linkRef`: kept in attribute `keptRef` (see its owner); never deleted here.
    void keep(const ClusterLink *linkRef);
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    void mergeInto(ArrayList<ClusterLink> *outputRef);
};

#endif
