#ifndef __DISCONTINUITY_CLUSTER_PAIR__
#define __DISCONTINUITY_CLUSTER_PAIR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"

/** A directed pair and the deterministic non-overlapping initial frontier. */
class ClusterPair {
  private:
    ClusterEndpoint receiver;
    ClusterEndpoint source;
    static void appendDisjoint(const ClusterEndpoint &receiver, const ClusterEndpoint &source,
        ArrayList<ClusterPair> *output);
  public:
    ClusterPair();
    ClusterPair(const ClusterEndpoint &inReceiver, const ClusterEndpoint &inSource);
    const ClusterEndpoint &getReceiver() const;
    const ClusterEndpoint &getSource() const;
    static void buildInitial(ClusterNode *root, ArrayList<ClusterPair> *output);
};

#endif
