#ifndef __GALERKIN_OCCLUDER_TEST__
#define __GALERKIN_OCCLUDER_TEST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"

/**
Ray tests of a Galerkin solve against its own data: faces of the
GalerkinFaceTable, nodes of the GalerkinGeometryTable and candidate lists of
shaft culling. They give the answers that RenderPark's face and geometry ray
tests (of the scene the tables were filled from) give on the same geometry,
in the same order, for the shadow rays of the solve: the first face hit is returned
(any hit, not the nearest one) and *maximumDistance becomes its distance.

Stateless: every method is static and reads only its arguments.
*/
class GalerkinOccluderTest {
  private:
    // Relative margin of the bounding box of a face set made by shaft culling
    static const double FACE_SET_RELATIVE_MARGIN;

    GalerkinOccluderTest();

    /** The test of a bounding box before the faces or children inside it */
    /// BORROW: `rayRef`, `maximumDistanceRef`: valid during the call; never deleted here.
    static BOOLEAN boundsPreTest(
        const AxisAlignedBoundingBox &bounds,
        const Ray *rayRef,
        double minimumDistance,
        const double *maximumDistanceRef,
        double epsilon);
    /// BORROW: `rayRef`, `maximumDistanceRef`: valid during the call; never deleted here.
    static int nodeFirstHit(
        const GalerkinFaceTable &faces,
        const GalerkinGeometryTable &geometries,
        int node,
        const Ray *rayRef,
        double minimumDistance,
        double *maximumDistanceRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

  public:
    /**
    Whether the ray hits the face within [minimumDistance, *maximumDistance]
    from the sides accepted; on a hit *maximumDistance becomes its distance.
    An excluded face is never hit.
    */
    /// BORROW: `rayRef`, `maximumDistanceRef`: valid during the call; never deleted here.
    static BOOLEAN faceHit(
        const GalerkinFaceTable &faces,
        int face,
        const Ray *rayRef,
        BOOLEAN acceptFront,
        BOOLEAN acceptBack,
        double minimumDistance,
        double *maximumDistanceRef,
        const GalerkinRayExclusions &exclusions);
    /** The first face of the node faces (a primitive node) hit from the front, or -1 */
    /// BORROW: `rayRef`, `maximumDistanceRef`: valid during the call; never deleted here.
    static int nodeFacesFirstHit(
        const GalerkinFaceTable &faces,
        const GalerkinGeometryTable &geometries,
        int node,
        const Ray *rayRef,
        double minimumDistance,
        double *maximumDistanceRef,
        const GalerkinRayExclusions &exclusions);
    /** The first face of a face set of the candidate list hit from the front, or -1 */
    /// BORROW: `rayRef`, `maximumDistanceRef`: valid during the call; never deleted here.
    static int faceSetFirstHit(
        const GalerkinFaceTable &faces,
        const GalerkinCandidateList &candidates,
        int entry,
        const Ray *rayRef,
        double minimumDistance,
        double *maximumDistanceRef,
        const GalerkinRayExclusions &exclusions);
    /** The first face of the candidate list hit from the front, or -1 */
    /// BORROW: `candidatesRef`, `rayRef`, `maximumDistanceRef`: valid during the call; never
    /// deleted here.
    static int candidatesFirstHit(
        const GalerkinFaceTable &faces,
        const GalerkinGeometryTable &geometries,
        const GalerkinCandidateList *candidatesRef,
        const Ray *rayRef,
        double minimumDistance,
        double *maximumDistanceRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);
    /**
    The bounding box of a face set made by shaft culling: the union of the
    bounds of its faces, with a relative margin
    */
    static AxisAlignedBoundingBox faceSetBounds(
        const GalerkinFaceTable &faces,
        const ArrayList<int> &faceList,
        double epsilon);
};

#endif
