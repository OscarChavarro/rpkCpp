#ifndef __DISCONTINUITY_LOCATOR__
#define __DISCONTINUITY_LOCATOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

/**
The discontinuity location of one receiver patch, before the solve
(doc/discontinuityMeshing.md, "Discontinuity location"):

- D0: the contact lines of the patches that touch or cross the receiver;
- for every source polygon of level <= N facing the receiver: the shadow
  S_v of the occluders seen from every source vertex v (central projection
  onto the receiver plane, union with Weiler-Atherton), whose edges are the
  VE events; the umbra (intersection of the S_v) and the penumbra (their
  union minus the umbra); and the EV events, the projection of the source
  through every occluder vertex. VE and EV segments are clipped to the
  closed penumbra.

The segments are clipped to the patch, the ones on its boundary dropped,
collinear overlapping ones merged and the rest sorted in canonical order.
The occluders of a source are the patches with a part in front of both the
receiver and the source, facing the source (the shadow rays only hit front
faces), taken from the OccluderIndex candidates and inside the shaft, the
convex hull of the source and the receiver (a patch outside it cuts no
segment between them). An abandoned clip leaves
the pair unclassified and without segments, and so does a pair over one of
the budgets (decision 15): more than MAXIMUM_OCCLUDERS_PER_PAIR occluders,
or more than MAXIMUM_EVENT_SEGMENTS_PER_PAIR VE and EV segments. They bound
the work and the memory of one pair, so that the location of a large scene
grows with its pairs, not with their product by the scene size; its
unclassified pairs fall back to shadow rays.
Writes only the receiver's DiscontinuityTable; the clipper is the worker's.
Stateless.
*/
class DiscontinuityLocator {
  private:
    static const double RELATIVE_TOLERANCE;
    // The Weiler-Atherton clipper merges vertices closer than 1e-4 (absolute)
    // and fails on polygons of that size: shadow pieces thinner than ten
    // times that are dropped (their shadow is negligible)
    static const double MINIMUM_PIECE_WIDTH;
    static const double CLIPPER_MERGE_DISTANCE;
    // Decision 15: per (receiver, source) pair budgets
    static const long MAXIMUM_OCCLUDERS_PER_PAIR = 128;
    static const long MAXIMUM_EVENT_SEGMENTS_PER_PAIR = 2048;

    /// OWN: `polygon`: deleted by the callee.
    /// OWN (return): new object; the caller deletes it.
    static Polygon2D *sanitized(Polygon2D *polygon);

    static BOOLEAN isTooThin(const ArrayList<Vector2Dd> &polygon);

    static double planeDistance(const Vector3Dd &normal, double constant, const Vector3Dd &point);
    /// BORROW: `meshRef`, `polygonRef`: valid during the call; never deleted here.
    static void patchPolygon(const PatchMesh *meshRef, ArrayList<Vector3Dd> *polygonRef);
    /// BORROW: `meshRef`, `minimumRef`, `maximumRef`: valid during the call; never deleted here.
    static void patchBox(const PatchMesh *meshRef, Vector3Dd *minimumRef, Vector3Dd *maximumRef);
    /// BORROW: `receiverRef`, `segmentsRef`: valid during the call; never deleted here.
    static void addSegment(
        const PatchMesh *receiverRef,
        const Vector2Dd &a,
        const Vector2Dd &b,
        const DiscontinuitySegment &model,
        double tolerance,
        ArrayList<DiscontinuitySegment> *segmentsRef);
    /// BORROW: `receiverRef`, `meshesRef`, `indexRef`, `candidatesRef`, `bufferRef`, `segmentsRef`:
    /// valid during the call; never deleted here.
    static void addContactSegments(
        const PatchMesh *receiverRef,
        const ArrayList<PatchMesh *> *meshesRef,
        const OccluderIndex *indexRef,
        double tolerance,
        ArrayList<int> *candidatesRef,
        ArrayList<int> *bufferRef,
        ArrayList<DiscontinuitySegment> *segmentsRef);
    /// BORROW: `receiverRef`, `sourceRef`, `candidateRef`: valid during the call; never deleted
    /// here.
    static BOOLEAN isOccluder(
        const PatchMesh *receiverRef,
        const SourcePolygon *sourceRef,
        const PatchMesh *candidateRef,
        const Vector3Dd &boxMinimum,
        const Vector3Dd &boxMaximum,
        double tolerance);
    /// BORROW: `receiverRef`, `sourceRef`, `normalsRef`, `constantsRef`: valid during the call;
    /// never deleted here.
    static void shaftPlanes(
        const PatchMesh *receiverRef,
        const SourcePolygon *sourceRef,
        double tolerance,
        ArrayList<Vector3Dd> *normalsRef,
        ArrayList<double> *constantsRef);
    /// BORROW: `candidateRef`: valid during the call; never deleted here.
    static BOOLEAN insideShaft(
        const PatchMesh *candidateRef,
        const ArrayList<Vector3Dd> &normals,
        const ArrayList<double> &constants,
        double tolerance);
    /// OWN: `accumulated`, `added`: taken by the callee: deleted there, or returned as the result.
    /// BORROW: `clipperRef`, `abandonedRef`: valid during the call; never deleted here.
    /// OWN (return): new polygon, or one of the two given, or null; the caller deletes it.
    static Polygon2D *unionInto(
        Polygon2D *accumulated,
        Polygon2D *added,
        WeilerAthertonPolygonClipper *clipperRef,
        BOOLEAN *abandonedRef);
    /// BORROW: `receiverRef`, `occluderRef`, `pieceRef`: valid during the call; never deleted here.
    static BOOLEAN occluderPiece(
        const PatchMesh *receiverRef,
        const Vector3Dd &vertex,
        const PatchMesh *occluderRef,
        BOOLEAN requireFacing,
        double tolerance,
        ArrayList<Vector2Dd> *pieceRef);
    /// BORROW: `receiverRef`, `sourceRef`, `clipperRef`, `abandonedRef`: valid during the call;
    /// never deleted here.
    /// OWN (return): new polygon, or null; the caller deletes it.
    static Polygon2D *penumbraOuterBound(
        const PatchMesh *receiverRef,
        const SourcePolygon *sourceRef,
        const ArrayList<const PatchMesh *> &occluders,
        WeilerAthertonPolygonClipper *clipperRef,
        double tolerance,
        BOOLEAN *abandonedRef);
    /// BORROW: `receiverRef`, `clipperRef`, `abandonedRef`: valid during the call; never deleted
    /// here.
    /// OWN (return): new polygon, or null; the caller deletes it.
    static Polygon2D *shadowFromVertex(
        const PatchMesh *receiverRef,
        const Vector3Dd &vertex,
        const ArrayList<const PatchMesh *> &occluders,
        WeilerAthertonPolygonClipper *clipperRef,
        double tolerance,
        BOOLEAN *abandonedRef);
    /// BORROW: `segmentsRef`: valid during the call; never deleted here.
    static void addEdgeSegments(
        const Polygon2D &polygon,
        const Polygon2D &penumbra,
        const DiscontinuitySegment &model,
        double tolerance,
        ArrayList<DiscontinuitySegment> *segmentsRef);
    /// BORROW: `receiverRef`, `sourceRef`, `segmentsRef`: valid during the call; never deleted
    /// here.
    static void abandonPair(
        PatchMesh *receiverRef,
        const SourcePolygon *sourceRef,
        long firstSegment,
        DiscontinuityTable::UnclassifiedCause cause,
        ArrayList<DiscontinuitySegment> *segmentsRef);
    /// BORROW: `receiverRef`, `sourceRef`, `meshesRef`, `indexRef`, `clipperRef`, `candidatesRef`,
    /// `bufferRef`, `segmentsRef`: valid during the call; never deleted here.
    static void locateSource(
        PatchMesh *receiverRef,
        const SourcePolygon *sourceRef,
        const ArrayList<PatchMesh *> *meshesRef,
        const OccluderIndex *indexRef,
        WeilerAthertonPolygonClipper *clipperRef,
        double tolerance,
        ArrayList<int> *candidatesRef,
        ArrayList<int> *bufferRef,
        ArrayList<DiscontinuitySegment> *segmentsRef);
    static BOOLEAN precedes(const DiscontinuitySegment &a, const DiscontinuitySegment &b, BOOLEAN byStartX);
    /// BORROW: `segmentsRef`: valid during the call; never deleted here.
    static void sortSegments(ArrayList<DiscontinuitySegment> *segmentsRef, BOOLEAN byStartX);
    /// BORROW: `receiverRef`, `segmentsRef`: valid during the call; never deleted here.
    static void finish(
        const PatchMesh *receiverRef,
        double tolerance,
        ArrayList<DiscontinuitySegment> *segmentsRef);

  public:
    /**
    @param indexRef the boxes of the meshes, in their order
    @param withEvents false: the contact lines only
    */
    /// BORROW: `receiverRef`, `meshesRef`, `sourcesRef`, `indexRef`, `clipperRef`: valid during the
    /// call; never deleted here.
    static void locate(
        PatchMesh *receiverRef,
        const ArrayList<PatchMesh *> *meshesRef,
        const ArrayList<SourcePolygon *> *sourcesRef,
        const OccluderIndex *indexRef,
        BOOLEAN withEvents,
        WeilerAthertonPolygonClipper *clipperRef);
};

#endif
