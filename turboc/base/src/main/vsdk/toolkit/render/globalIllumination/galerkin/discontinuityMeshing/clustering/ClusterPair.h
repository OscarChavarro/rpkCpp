#ifndef __DISCONTINUITY_CLUSTER_PAIR__
#define __DISCONTINUITY_CLUSTER_PAIR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"

/** A directed pair and the deterministic non-overlapping initial frontier. */
class ClusterPair {
  private:
    ClusterEndpoint receiver;
    ClusterEndpoint source;
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    static void appendDisjoint(const ClusterEndpoint &receiver, const ClusterEndpoint &source,
        ArrayList<ClusterPair> *outputRef);
  public:
    ClusterPair();
    ClusterPair(const ClusterEndpoint &inReceiver, const ClusterEndpoint &inSource);
    const ClusterEndpoint &getReceiver() const;
    const ClusterEndpoint &getSource() const;
    /// ARENA: `rootRef`: node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    static void buildInitial(ClusterNode *rootRef, ArrayList<ClusterPair> *outputRef);
};

#endif
