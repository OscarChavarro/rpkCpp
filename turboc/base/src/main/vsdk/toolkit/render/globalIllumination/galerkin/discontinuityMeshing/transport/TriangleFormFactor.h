#ifndef __TRIANGLE_FORM_FACTOR__
#define __TRIANGLE_FORM_FACTOR__

#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
Element-to-element form factor of two triangles by cubature: a rule on the
receiver and one on the source, the point-to-point kernel
cos(theta_x) cos(theta_y) / (pi r^2) times the visibility of a shadow ray
through the scene's visibility query, as the Galerkin engine computes it
([BEKA1996] equation 1). The point-to-source form factor at a receiver node
is bounded by 1 (see FormFactorStrategy::boundPointToAreaFormFactors for
why the cubature estimate exceeds it near shared edges). The visibility
class of the link decides: no link in the umbra, no shadow ray outside the
penumbra.
Stateless: the rules are given, the buffers are the worker's.
*/
class TriangleFormFactor {
  private:
    static const int MAXIMUM_NODES = 20;

    /** The unoccluded kernel, and the visible one through *visibleKernel */
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`, `visibleKernelRef`:
    /// valid during the call; never deleted here.
    static double kernel(
        const Vector3Dd &x,
        const Vector3Dd &y,
        const TriangleElement *receiverRef,
        const TriangleElement *sourceRef,
        BOOLEAN sampleVisibility,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon,
        double *visibleKernelRef);

  public:
    /** Whether the segment from y to x is free of front faces, the receiver and source patches excluded */
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call; never deleted here.
    static BOOLEAN unoccluded(
        const Vector3Dd &x,
        const Vector3Dd &y,
        const TriangleElement *receiverRef,
        const TriangleElement *sourceRef,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon);

    /**
    The link from source to receiver, or null when the form factor is 0
    (facing away, in the umbra, or occluded at every cubature node)
    */
    /// ARENA: `receiverRef`, `sourceRef`: element of the tree of its `PatchMesh`; deleted with the
    /// patch mesh.
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleLink *createLink(
        TriangleElement *receiverRef,
        TriangleElement *sourceRef,
        const CubatureRule &receiverRule,
        const CubatureRule &sourceRule,
        const VisibilityClassifier &classifier,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon);
};

#endif
