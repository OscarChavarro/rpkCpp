#ifndef __DISCONTINUITY_CLUSTER_TRANSPORT__
#define __DISCONTINUITY_CLUSTER_TRANSPORT__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterPair.h"

class SceneQuery;
class WorkerScratch;

/** Fixed-sample form-factor estimate for pairs containing a cluster.
    Every sample pair uses the cosines of its two triangles (both must face
    each other), not the isotropic cosine 1/4 of [SILL1995a] (decision 15).
    Coincident samples require subdivision; the estimate alone is not valid. */
class ClusterTransport {
  private:

    double formFactor;
    double minimumFactor;
    double maximumFactor;
    bool coincidentSamples;
  public:
    ClusterTransport();
    void evaluate(const ClusterPair &pair, const SceneQuery *sceneQuery, WorkerScratch *scratch, double epsilon);
    double getFormFactor() const;
    double getMinimumFactor() const;
    double getMaximumFactor() const;
    bool hasCoincidentSamples() const;
    ColorRgb estimateError(const ClusterPair &pair) const;
};

#endif
