#ifndef __DISCONTINUITY_CLUSTER_LINK__
#define __DISCONTINUITY_CLUSTER_LINK__

#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"

/** A directed pair and its fixed geometry/visibility samples. */
class ClusterLink {
  private:
    ClusterPair pair;
    ClusterTransport transport;
  public:
    ClusterLink();
    ClusterLink(const ClusterPair &inPair, const SceneQuery *sceneQuery, WorkerScratch *scratch, double epsilon);
    const ClusterPair &getPair() const;
    const ClusterTransport &getTransport() const;
};

#endif
