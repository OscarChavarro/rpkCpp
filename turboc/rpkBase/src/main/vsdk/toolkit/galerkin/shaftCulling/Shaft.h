#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __SHAFT__
#define __SHAFT__

/**
References:

- [HAIN1991] Haines, E. A. and Wallace, J. R. "Shaft culling for efficient ray-traced radiosity",
  2nd Euro-graphics Workshop on Rendering, Barcelona, Spain, May 1991
*/

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/scene/Polygon.h"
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
    #define MAX_SKIP_ELEMENTS 2
    // Maximum 16 numberOfPlanesInSet in plane-set: maximum 8 for a box-to-box shaft (see figure [HAIN1991].2),
    // maximum 2 times the total number of vertices for a patch-to-patch shaft
    #define SHAFT_MAX_PLANES 16
    #define NUMBER_OF_AXES 3
    #define MIN_MAX_DIMENSIONS 6 // 2 * NUMBER_OF_AXES bounds of a box: minimum then maximum corner
    #define NONE -1

  private:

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

    static ShaftPlanePosition testPolygonWithRespectToPlane(const Polygon *polygon, const Vector3Dd *normal, double d, double epsilon);
    static void fillInPlane(ShaftPlane *plane, double nx, double ny, double nz, double d);

    static bool
    verifyPolygonWithRespectToPlane(
        const Polygon *polygon,
        const Vector3Dd *normal,
        double d,
        ShaftPlanePosition side,
        double epsilon);

    static ShaftPlanePosition testPointWithRespectToPlane(const Vector3Dd *p, const Vector3Dd *normal, double d, double epsilon);
    static int compareShaftPlanes(const ShaftPlane *plane1, const ShaftPlane *plane2, double epsilon);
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
    static void keep(RpkGeometry *geometry, ArrayList<RpkGeometry *> *candidateList, double epsilon);

    void constructPolygonToPolygonPlanes(const Polygon *p1, const Polygon *p2, double epsilon);
    ShaftPlanePosition shaftPatchTest(Patch *patch, double epsilon);
    bool closedGeometry(const RpkGeometry *geometry) const;
    int uniqueShaftPlane(const ShaftPlane *parameterPlane, double epsilon) const;
    ShaftPlanePosition boundingBoxTest(const AxisAlignedBoundingBox *parameterBoundingBox, double epsilon) const;
    void cullPatches(const ArrayList<Patch *> *patchList, ArrayList<Patch *> *culledPatchList, double epsilon);
    bool patchIsOnOmitSet(unsigned id) const;
    void shaftCullOpen(RpkGeometry *geometry, ArrayList<RpkGeometry *> *candidateList, ShaftCullStrategy strategy, double epsilon);

  public:
    Shaft();

    static void freeCandidateList(ArrayList<RpkGeometry *> *candidateList);

    bool isCut() const;
    void constructFromBoundingBoxes(AxisAlignedBoundingBox *boundingBox1, AxisAlignedBoundingBox *boundingBox2, double epsilon);
    void constructFromPolygonToPolygon(const Polygon *polygon1, const Polygon *polygon2, double epsilon);
    void setShaftOmit(Patch *patch);
    void setShaftDontOpen(RpkGeometry *geometry);

    void
    doCulling(
        const ArrayList<RpkGeometry *> *world,
        ArrayList<RpkGeometry *> *candidateList,
        ShaftCullStrategy strategy,
        double epsilon);

    void
    cullGeometry(
        RpkGeometry *geometry,
        ArrayList<RpkGeometry *> *candidateList,
        ShaftCullStrategy strategy,
        double epsilon);
};

#endif
