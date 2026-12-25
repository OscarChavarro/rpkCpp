#ifndef __DISCONT_CLUSTER_TRANSPORT__
#define __DISCONT_CLUSTER_TRANSPORT__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"

class GalerkinVisibilityQuery;
class TriangleElement;
class WorkerScratch;

/** Fixed-sample form-factor estimate for pairs containing a cluster.
    Every sample pair uses the cosines of its two triangles (both must face
    each other), not the isotropic cosine 1/4 of [SILL1995a] (decision 15).
    Coincident samples require subdivision; the estimate alone is not valid. */
class ClusterTransport {
  private:
    // Barycentric coordinates of the area samples (static locals of
    // samplePoint in the cpp port)
    static const double SAMPLE_U[4];
    static const double SAMPLE_V[4];

    double formFactor;
    double minimumFactor;
    double maximumFactor;
    BOOLEAN coincidentSamples;

    // File-local functions of the cpp port
    static int sampleCount(const ClusterEndpoint &endpoint);
    /// ARENA (return): element of the tree of its `PatchMesh`; deleted with the patch mesh.
    static const TriangleElement *sampleTriangle(const ClusterEndpoint &endpoint, int index);
    static double surfaceArea(const ClusterEndpoint &endpoint);
    /// BORROW: `triangleRef`: valid during the call; never deleted here.
    static Vector3Dd samplePoint(const TriangleElement *triangleRef, int index);
  public:
    ClusterTransport();
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call; never deleted here.
    void evaluate(const ClusterPair &pair, const GalerkinVisibilityQuery *visibilityQueryRef, WorkerScratch *scratchRef, double epsilon);
    double getFormFactor() const;
    double getMinimumFactor() const;
    double getMaximumFactor() const;
    BOOLEAN hasCoincidentSamples() const;
    ColorRgb estimateError(const ClusterPair &pair) const;
};

#endif
