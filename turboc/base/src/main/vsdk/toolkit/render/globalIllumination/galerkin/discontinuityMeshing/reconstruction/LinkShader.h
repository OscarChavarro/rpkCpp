#ifndef __LINK_SHADER__
#define __LINK_SHADER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"

/**
The radiance at a node of the local mesh ([LISC1993] section 6, figure 5):

- A: the radiance of the leaf element that contains the node, averaged over
  the leaves that share it when it lies on their boundary;
- B: E + rho sum, over the links of the leaf containing the node and of its
  ancestors, of the analytic point form factor to the link's source element
  times the visible fraction of the link times the source radiance;
- D: B, with the visibility of the links that may be partial and whose
  source is on a source polygon taken at the node from the shadow regions
  of that polygon: 1 outside its penumbra, 0 in its umbra, and in the
  penumbra (or on a region boundary) recomputed with shadow rays to
  stratified points of the source element.

Reads only data that the solve no longer changes. Stateless.
*/
class LinkShader {
  public:
    enum Method {
        METHOD_A = 0,
        METHOD_B = 1,
        METHOD_D = 2
    };

  private:
    // Stratified points of method D: the centroids of the 16 triangles of a 4 x 4 subdivision
    static const int STRATIFICATION = 4;
    // Source polygons whose class at a node is remembered while shading it
    static const int NODE_CLASS_CACHE = 8;

    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; deleted with the patch mesh.
    /// BORROW: `leavesRef`: valid during the call; never deleted here.
    static void collectLeaves(
        const TriangleElement *elementRef,
        const Vector2Dd &point,
        double tolerance,
        ArrayList<const TriangleElement *> *leavesRef);
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call; never deleted here.
    static double nodeVisibility(
        const Vector3Dd &point,
        const TriangleElement *receiverRef,
        const TriangleElement *sourceRef,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon);

  public:
    /**
    @param leafRef the leaf of the node, for methods B and D
    @param recomputeVisibility for method D: whether the source polygons
    have shadow regions (the solve located the events)
    */
    /// BORROW: `meshRef`, `leafRef`, `visibilityQueryRef`, `scratchRef`: valid during the call;
    /// never deleted here.
    static ColorRgb radianceAt(
        Method method,
        const PatchMesh *meshRef,
        const TriangleElement *leafRef,
        const Vector2Dd &point,
        BOOLEAN recomputeVisibility,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon);
};

#endif
