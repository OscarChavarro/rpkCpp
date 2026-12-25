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

    /// BORROW: table of the state; must outlive this shaft; never deleted here.
    const GalerkinFaceTable *const facesRef; // Not owned; geometry and bounds of the culled faces
    /// BORROW: table of the state; must outlive this shaft; never deleted here.
    const GalerkinGeometryTable *const geometriesRef; // Not owned; the nodes culled
    /// BORROW: box of the caller of `constructFromBoundingBoxes`; must live during the culling;
    /// null for polygons.
    AxisAlignedBoundingBox *referenceItem1Ref; // Bounding boxes of the reference items
    /// BORROW: box of the caller of `constructFromBoundingBoxes`; must live during the culling;
    /// null for polygons.
    AxisAlignedBoundingBox *referenceItem2Ref;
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

    /// BORROW: `polygonRef`, `normalRef`: valid during the call; never deleted here.
    static ShaftPlanePosition testPolygonWithRespectToPlane(const ShaftPolygon *polygonRef, const Vector3Dd *normalRef, double d, double epsilon);
    /// BORROW: `planeRef`: valid during the call; never deleted here.
    static void fillInPlane(ShaftPlane *planeRef, double nx, double ny, double nz, double d);

    /// BORROW: `polygonRef`, `normalRef`: valid during the call; never deleted here.
    static BOOLEAN
    verifyPolygonWithRespectToPlane(
        const ShaftPolygon *polygonRef,
        const Vector3Dd *normalRef,
        double d,
        ShaftPlanePosition side,
        double epsilon);

    /// BORROW: `pRef`, `normalRef`: valid during the call; never deleted here.
    static ShaftPlanePosition testPointWithRespectToPlane(const Vector3Dd *pRef, const Vector3Dd *normalRef, double d, double epsilon);
    /// BORROW: `plane1Ref`, `plane2Ref`: valid during the call; never deleted here.
    static int compareShaftPlanes(const ShaftPlane *plane1Ref, const ShaftPlane *plane2Ref, double epsilon);
    /// BORROW: `ownFlagRef`, `otherFlagRef`: valid during the call; never deleted here.
    static void lowerBoundContribution(double own, double other, double epsilon, BOOLEAN *ownFlagRef, BOOLEAN *otherFlagRef);
    /// BORROW: `ownFlagRef`, `otherFlagRef`: valid during the call; never deleted here.
    static void upperBoundContribution(double own, double other, double epsilon, BOOLEAN *ownFlagRef, BOOLEAN *otherFlagRef);
    static double boundValue(const AxisAlignedBoundingBox &box, int bound);
    static double nearestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box);
    static double farthestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box);
    /// BORROW: `hasMinMax1Ref`, `hasMinMax2Ref`: valid during the call; never deleted here.
    static void computeContributionFlags(
        const AxisAlignedBoundingBox &box1,
        const AxisAlignedBoundingBox &box2,
        BOOLEAN *hasMinMax1Ref,
        BOOLEAN *hasMinMax2Ref,
        double epsilon);

    /// BORROW: `p1Ref`, `p2Ref`: valid during the call; never deleted here.
    void constructPolygonToPolygonPlanes(const ShaftPolygon *p1Ref, const ShaftPolygon *p2Ref, double epsilon);
    ShaftPlanePosition shaftFaceTest(int face, double epsilon);
    BOOLEAN closedNode(int node) const;
    /// BORROW: `parameterPlaneRef`: valid during the call; never deleted here.
    int uniqueShaftPlane(const ShaftPlane *parameterPlaneRef, double epsilon) const;
    /// BORROW: `parameterBoundingBoxRef`: valid during the call; never deleted here.
    ShaftPlanePosition boundingBoxTest(const AxisAlignedBoundingBox *parameterBoundingBoxRef, double epsilon) const;
    /// BORROW: `culledFacesRef`: valid during the call; never deleted here.
    void cullFace(int face, ArrayList<int> *culledFacesRef, double epsilon);
    BOOLEAN faceIsOnOmitSet(int face) const;
    /// BORROW: `candidateListRef`: valid during the call; never deleted here.
    void addFaceSet(const ArrayList<int> &culledFaces, GalerkinCandidateList *candidateListRef, double epsilon) const;
    /// BORROW: `candidateListRef`: valid during the call; never deleted here.
    void shaftCullOpenNode(int node, GalerkinCandidateList *candidateListRef, ShaftCullStrategy strategy, double epsilon);
    /// BORROW: `candidateListRef`: valid during the call; never deleted here.
    void cullFaceSet(const GalerkinCandidateList &world, int entry, GalerkinCandidateList *candidateListRef, ShaftCullStrategy strategy, double epsilon);

  public:
    /// BORROW: `inFacesRef`: kept in attribute `facesRef` (see its owner); never deleted here.
    /// BORROW: `inGeometriesRef`: kept in attribute `geometriesRef` (see its owner); never deleted
    /// here.
    Shaft(const GalerkinFaceTable *inFacesRef, const GalerkinGeometryTable *inGeometriesRef);

    BOOLEAN isCut() const;
    /// BORROW: `boundingBox1Ref`: kept in attribute `referenceItem1Ref` (see its owner); never
    /// deleted here.
    /// BORROW: `boundingBox2Ref`: kept in attribute `referenceItem2Ref` (see its owner); never
    /// deleted here.
    void constructFromBoundingBoxes(AxisAlignedBoundingBox *boundingBox1Ref, AxisAlignedBoundingBox *boundingBox2Ref, double epsilon);
    /// BORROW: `polygon1Ref`, `polygon2Ref`: valid during the call; never deleted here.
    void constructFromPolygonToPolygon(const ShaftPolygon *polygon1Ref, const ShaftPolygon *polygon2Ref, double epsilon);
    /** Marks a face (the source or receiver of the interaction) as one not to keep */
    void setShaftOmit(int face);
    /** Marks a node (a cluster source or receiver) as one not to open */
    void setShaftDontOpen(int node);

    /** Appends to candidateList the entries of world that overlap or lie inside the shaft */
    /// BORROW: `worldRef`, `candidateListRef`: valid during the call; never deleted here.
    void
    doCulling(
        const GalerkinCandidateList *worldRef,
        GalerkinCandidateList *candidateListRef,
        ShaftCullStrategy strategy,
        double epsilon);

    /** Appends to candidateList the node, or its parts, when it overlaps or lies inside the shaft */
    /// BORROW: `candidateListRef`: valid during the call; never deleted here.
    void
    cullNode(
        int node,
        GalerkinCandidateList *candidateListRef,
        ShaftCullStrategy strategy,
        double epsilon);
};

#endif
