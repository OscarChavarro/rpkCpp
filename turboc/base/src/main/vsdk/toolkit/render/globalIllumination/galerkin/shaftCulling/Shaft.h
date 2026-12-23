#ifndef __SHAFT__
#define __SHAFT__

/**
References:

- [HAIN1991] Haines, E. A. and Wallace, J. R. "Shaft culling for efficient ray-traced radiosity",
  2nd Euro-graphics Workshop on Rendering, Barcelona, Spain, May 1991
*/

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftCullStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPlane.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPlanePosition.h"

/**
The shaft is the region bounded by extent and referenceItem1 and referenceItem2 (if defined)
and on the negative side of the numberOfPlanesInSet

Note: the name "Shaft" can be misleading. From [HAIN1991] can be seen that this is more
a kind of convex envelope.

Shaft culling reads the faces of the GalerkinFaceTable and the nodes of the
GalerkinGeometryTable, and writes the occluder candidates that it keeps to a
GalerkinCandidateList: nodes kept whole, and face sets with the faces of the
primitive nodes it opens that lie in the shaft. A Shaft is mutable, owned by
one culling pass.
*/
class Shaft {
  private:
    static const int MAX_SKIP_ELEMENTS = 2;
    // A face is a triangle or a quadrilateral
    static const int MAXIMUM_FACE_VERTICES = 4;
    // Maximum 16 numberOfPlanesInSet in plane-set: maximum 8 for a box-to-box shaft (see figure [HAIN1991].2),
    // maximum 2 times the total number of vertices for a patch-to-patch shaft
    static const int SHAFT_MAX_PLANES = 16;
    static const int NUMBER_OF_AXES = 3;
    static const int MIN_MAX_DIMENSIONS = 2 * NUMBER_OF_AXES; // Bounds of a box: minimum then maximum corner
    static const int NONE = -1;

    const GalerkinFaceTable *const faces; // Not owned; geometry and bounds of the culled faces
    const GalerkinGeometryTable *const geometries; // Not owned; the nodes culled
    AxisAlignedBoundingBox *referenceItem1; // Bounding boxes of the reference items
    AxisAlignedBoundingBox *referenceItem2;
    AxisAlignedBoundingBox extentBoundingBox;
    ShaftPlane planeSet[SHAFT_MAX_PLANES];
    long numberOfPlanesInSet;  // Number of planes in plane-set

    int facesToOmit[MAX_SKIP_ELEMENTS]; // Faces to be ignored during shaft culling, maximum 2
    int numberOfFacesToOmit;
    int nodesToAvoidOpening[MAX_SKIP_ELEMENTS]; // Nodes not to be opened during shaft culling, maximum 2
    int numberOfNodesToAvoidOpen;

    Vector3Dd center1; // The line segment from center1 to center2 is guaranteed
    // to lay within the shaft
    Vector3Dd center2;
    BOOLEAN cut; // A boolean initialized to FALSE when the shaft is created and set
    // to TRUE during shaft culling if there are patches that cut the shaft. If
    // after shaft culling, this flag is TRUE, there is full occlusion due to
    // one occluder.
    // As soon as such a situation is detected, shaft culling ends and the
    // occluder in question is the first patch in the returned candidate list.
    // The candidate list does not contain all occluder!

    static ShaftPlanePosition testPolygonWithRespectToPlane(const ShaftPolygon *polygon, const Vector3Dd *normal, double d, double epsilon);
    static void fillInPlane(ShaftPlane *plane, double nx, double ny, double nz, double d);

    static BOOLEAN
    verifyPolygonWithRespectToPlane(
        const ShaftPolygon *polygon,
        const Vector3Dd *normal,
        double d,
        ShaftPlanePosition side,
        double epsilon);

    static ShaftPlanePosition testPointWithRespectToPlane(const Vector3Dd *p, const Vector3Dd *normal, double d, double epsilon);
    static int compareShaftPlanes(const ShaftPlane *plane1, const ShaftPlane *plane2, double epsilon);
    static void lowerBoundContribution(double own, double other, double epsilon, BOOLEAN *ownFlag, BOOLEAN *otherFlag);
    static void upperBoundContribution(double own, double other, double epsilon, BOOLEAN *ownFlag, BOOLEAN *otherFlag);
    static double boundValue(const AxisAlignedBoundingBox &box, int bound);
    static double nearestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box);
    static double farthestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box);
    static void computeContributionFlags(
        const AxisAlignedBoundingBox &box1,
        const AxisAlignedBoundingBox &box2,
        BOOLEAN *hasMinMax1,
        BOOLEAN *hasMinMax2,
        double epsilon);

    void constructPolygonToPolygonPlanes(const ShaftPolygon *p1, const ShaftPolygon *p2, double epsilon);
    ShaftPlanePosition shaftFaceTest(int face, double epsilon);
    BOOLEAN closedNode(int node) const;
    int uniqueShaftPlane(const ShaftPlane *parameterPlane, double epsilon) const;
    ShaftPlanePosition boundingBoxTest(const AxisAlignedBoundingBox *parameterBoundingBox, double epsilon) const;
    void cullFace(int face, ArrayList<int> *culledFaces, double epsilon);
    BOOLEAN faceIsOnOmitSet(int face) const;
    void addFaceSet(const ArrayList<int> &culledFaces, GalerkinCandidateList *candidateList, double epsilon) const;
    void shaftCullOpenNode(int node, GalerkinCandidateList *candidateList, ShaftCullStrategy strategy, double epsilon);
    void cullFaceSet(const GalerkinCandidateList &world, int entry, GalerkinCandidateList *candidateList, ShaftCullStrategy strategy, double epsilon);

  public:
    Shaft(const GalerkinFaceTable *inFaces, const GalerkinGeometryTable *inGeometries);

    BOOLEAN isCut() const;
    void constructFromBoundingBoxes(AxisAlignedBoundingBox *boundingBox1, AxisAlignedBoundingBox *boundingBox2, double epsilon);
    void constructFromPolygonToPolygon(const ShaftPolygon *polygon1, const ShaftPolygon *polygon2, double epsilon);
    /** Marks a face (the source or receiver of the interaction) as one not to keep */
    void setShaftOmit(int face);
    /** Marks a node (a cluster source or receiver) as one not to open */
    void setShaftDontOpen(int node);

    /** Appends to candidateList the entries of world that overlap or lie inside the shaft */
    void
    doCulling(
        const GalerkinCandidateList *world,
        GalerkinCandidateList *candidateList,
        ShaftCullStrategy strategy,
        double epsilon);

    /** Appends to candidateList the node, or its parts, when it overlaps or lies inside the shaft */
    void
    cullNode(
        int node,
        GalerkinCandidateList *candidateList,
        ShaftCullStrategy strategy,
        double epsilon);
};

#endif
