#ifndef __SHAFT__
#define __SHAFT__

/**
References:

- [HAIN1991] Haines, E. A. and Wallace, J. R. "Shaft culling for efficient ray-traced radiosity",
  2nd Euro-graphics Workshop on Rendering, Barcelona, Spain, May 1991
*/

#include "vsdk/toolkit/scene/FaceBoundsTable.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/skin/PatchSet.h"
#include "vsdk/toolkit/scene/ConvexPolygon.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShaftCullStrategy.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShaftPlane.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShaftPlanePosition.h"

/**
The shaft is the region bounded by extent and referenceItem1 and referenceItem2 (if defined)
and on the negative side of the numberOfPlanesInSet

Note: the name "Shaft" can be misleading. From [HAIN1991] can be seen that this is more
a kind of convex envelope.
*/
class Shaft {
  private:
    static MemoryPool<PatchSet> patchSetPool;
    static bool patchSetPoolInitialized;

    static constexpr int MAX_SKIP_ELEMENTS = 2;
    // Maximum 16 numberOfPlanesInSet in plane-set: maximum 8 for a box-to-box shaft (see figure [HAIN1991].2),
    // maximum 2 times the total number of vertices for a patch-to-patch shaft
    static constexpr int SHAFT_MAX_PLANES = 16;
    static constexpr int NUMBER_OF_AXES = 3;
    static constexpr int MIN_MAX_DIMENSIONS = 2 * NUMBER_OF_AXES; // Bounds of a box: minimum then maximum corner
    static constexpr int NONE = -1;

    const FaceBoundsTable *const faceBounds; // Owned by the scene; bounds of the culled patches
    AxisAlignedBoundingBox *referenceItem1; // Bounding boxes of the reference items
    AxisAlignedBoundingBox *referenceItem2;
    AxisAlignedBoundingBox extentBoundingBox;
    ShaftPlane planeSet[SHAFT_MAX_PLANES];
    long numberOfPlanesInSet;  // Number of planes in plane-set

    unsigned patchIdsToOmit[MAX_SKIP_ELEMENTS]; // Geometries to be ignored during shaft culling, maximum 2
    int numberOfGeometriesToOmit;
    int geometryIdsToAvoidOpening[MAX_SKIP_ELEMENTS]; // Geometries not to be opened during shaft culling, maximum 2
    int numberOfGeometriesToAvoidOpen;

    Vector3Dd center1; // The line segment from center1 to center2 is guaranteed
    // to lay within the shaft
    Vector3Dd center2;
    bool cut; // A boolean initialized to FALSE when the shaft is created and set
    // to TRUE during shaft culling if there are patches that cut the shaft. If
    // after shaft culling, this flag is TRUE, there is full occlusion due to
    // one occluder.
    // As soon as such a situation is detected, shaft culling ends and the
    // occluder in question is the first patch in the returned candidate list.
    // The candidate list does not contain all occluder!

    static ShaftPlanePosition testPolygonWithRespectToPlane(const ConvexPolygon *polygon, const Vector3Dd *normal, double d, double epsilon);
    static void fillInPlane(ShaftPlane *plane, double nx, double ny, double nz, double d);

    static bool
    verifyPolygonWithRespectToPlane(
        const ConvexPolygon *polygon,
        const Vector3Dd *normal,
        double d,
        ShaftPlanePosition side,
        double epsilon);

    static ShaftPlanePosition testPointWithRespectToPlane(const Vector3Dd *p, const Vector3Dd *normal, double d, double epsilon);
    static int compareShaftPlanes(const ShaftPlane *plane1, const ShaftPlane *plane2, double epsilon);
    static void ensurePatchSetPoolInitialized();
    static void lowerBoundContribution(double own, double other, double epsilon, bool *ownFlag, bool *otherFlag);
    static void upperBoundContribution(double own, double other, double epsilon, bool *ownFlag, bool *otherFlag);
    static double boundValue(const AxisAlignedBoundingBox &box, int bound);
    static double nearestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box);
    static double farthestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box);
    static void computeContributionFlags(
        const AxisAlignedBoundingBox &box1,
        const AxisAlignedBoundingBox &box2,
        bool *hasMinMax1,
        bool *hasMinMax2,
        double epsilon);
    PatchSet *createPatchSetWithPool(const java::ArrayList<Patch *> *patches, double epsilon) const;
    void keep(RpkGeometry *geometry, java::ArrayList<RpkGeometry *> *candidateList, double epsilon) const;

    void constructPolygonToPolygonPlanes(const ConvexPolygon *p1, const ConvexPolygon *p2, double epsilon);
    ShaftPlanePosition shaftPatchTest(Patch *patch, double epsilon);
    bool closedGeometry(const RpkGeometry *geometry) const;
    int uniqueShaftPlane(const ShaftPlane *parameterPlane, double epsilon) const;
    ShaftPlanePosition boundingBoxTest(const AxisAlignedBoundingBox *parameterBoundingBox, double epsilon) const;
    void cullPatches(const java::ArrayList<Patch *> *patchList, java::ArrayList<Patch *> *culledPatchList, double epsilon);
    bool patchIsOnOmitSet(unsigned id) const;
    void shaftCullOpen(RpkGeometry *geometry, java::ArrayList<RpkGeometry *> *candidateList, ShaftCullStrategy strategy, double epsilon);

  public:
    explicit Shaft(const FaceBoundsTable *inFaceBounds);

    static void freeCandidateList(java::ArrayList<RpkGeometry *> *candidateList);

    bool isCut() const;
    void constructFromBoundingBoxes(AxisAlignedBoundingBox *boundingBox1, AxisAlignedBoundingBox *boundingBox2, double epsilon);
    void constructFromPolygonToPolygon(const ConvexPolygon *polygon1, const ConvexPolygon *polygon2, double epsilon);
    void setShaftOmit(Patch *patch);
    void setShaftDontOpen(RpkGeometry *geometry);

    void
    doCulling(
        const java::ArrayList<RpkGeometry *> *world,
        java::ArrayList<RpkGeometry *> *candidateList,
        ShaftCullStrategy strategy,
        double epsilon);

    void
    cullGeometry(
        RpkGeometry *geometry,
        java::ArrayList<RpkGeometry *> *candidateList,
        ShaftCullStrategy strategy,
        double epsilon);
};

#endif
