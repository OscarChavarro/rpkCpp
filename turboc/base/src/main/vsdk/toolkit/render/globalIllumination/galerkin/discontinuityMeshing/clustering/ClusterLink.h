#ifndef __DISCONTINUITY_CLUSTER_LINK__
#define __DISCONTINUITY_CLUSTER_LINK__

#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"

/** A directed pair and its fixed geometry/visibility samples. */
class ClusterLink {
  private:
    ClusterPair pair;
    ClusterTransport transport;
  public:
    ClusterLink();
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call; never deleted here.
    ClusterLink(const ClusterPair &inPair, const GalerkinVisibilityQuery *visibilityQueryRef, WorkerScratch *scratchRef, double epsilon);
    const ClusterPair &getPair() const;
    const ClusterTransport &getTransport() const;
};

#endif
