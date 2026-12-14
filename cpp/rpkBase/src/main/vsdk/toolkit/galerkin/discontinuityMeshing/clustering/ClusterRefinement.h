#ifndef __DISCONTINUITY_CLUSTER_REFINEMENT__
#define __DISCONTINUITY_CLUSTER_REFINEMENT__

class ClusterPair;
class ClusterTransport;

/** Refinement choice for a link with at least one cluster endpoint. */
class ClusterRefinement {
  public:
    enum Decision { KEEP, SPLIT_RECEIVER, SPLIT_SOURCE };
    static Decision decide(const ClusterPair &pair, const ClusterTransport &transport,
        double minimumArea, double thresholdNumerator);
};

#endif
