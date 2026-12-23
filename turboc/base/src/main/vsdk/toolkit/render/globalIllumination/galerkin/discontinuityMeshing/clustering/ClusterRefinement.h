#ifndef __DISCONT_CLUSTER_REFINEMENT__
#define __DISCONT_CLUSTER_REFINEMENT__

#include "vsdk/toolkit/common/VSDK.h"

class ClusterEndpoint;
class ClusterPair;
class ClusterTransport;

/** Refinement choice for a link with at least one cluster endpoint. */
class ClusterRefinement {
  private:
    // File-local functions of the cpp port
    static double areaOf(const ClusterEndpoint &e);
    static BOOLEAN canSplit(const ClusterEndpoint &e, double minimumArea);
    static BOOLEAN relevantDiscontinuities(const ClusterEndpoint &receiver, const ClusterEndpoint &source);
    static BOOLEAN boxesOverlap(const ClusterEndpoint &a, const ClusterEndpoint &b);

  public:
    enum Decision { KEEP, SPLIT_RECEIVER, SPLIT_SOURCE };
    static Decision decide(const ClusterPair &pair, const ClusterTransport &transport,
        double minimumArea, double thresholdNumerator);
};

#endif
