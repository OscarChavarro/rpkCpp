#ifndef __DISCONTINUITY_LOCATOR__
#define __DISCONTINUITY_LOCATOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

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
    static constexpr double RELATIVE_TOLERANCE = 1.0e-7;
    // The Weiler-Atherton clipper merges vertices closer than 1e-4 (absolute)
    // and fails on polygons of that size: shadow pieces thinner than ten
    // times that are dropped (their shadow is negligible)
    static constexpr double MINIMUM_PIECE_WIDTH = 1.0e-3;
    static constexpr double CLIPPER_MERGE_DISTANCE = 2.0e-4;
    // Decision 15: per (receiver, source) pair budgets
    static constexpr long MAXIMUM_OCCLUDERS_PER_PAIR = 128;
    static constexpr long MAXIMUM_EVENT_SEGMENTS_PER_PAIR = 2048;

    static Polygon2D *sanitized(Polygon2D *polygon);

    static bool isTooThin(const java::ArrayList<Vector2Dd> &polygon);

    static double planeDistance(const Vector3Dd &normal, double constant, const Vector3Dd &point);
    static void patchPolygon(const PatchMesh *mesh, java::ArrayList<Vector3Dd> *polygon);
    static void patchBox(const PatchMesh *mesh, Vector3Dd *minimum, Vector3Dd *maximum);
    static void addSegment(
        const PatchMesh *receiver,
        const Vector2Dd &a,
        const Vector2Dd &b,
        const DiscontinuitySegment &model,
        double tolerance,
        java::ArrayList<DiscontinuitySegment> *segments);
    static void addContactSegments(
        const PatchMesh *receiver,
        const java::ArrayList<PatchMesh *> *meshes,
        const OccluderIndex *index,
        double tolerance,
        java::ArrayList<int> *candidates,
        java::ArrayList<int> *buffer,
        java::ArrayList<DiscontinuitySegment> *segments);
    static bool isOccluder(
        const PatchMesh *receiver,
        const SourcePolygon *source,
        const PatchMesh *candidate,
        const Vector3Dd &boxMinimum,
        const Vector3Dd &boxMaximum,
        double tolerance);
    static void shaftPlanes(
        const PatchMesh *receiver,
        const SourcePolygon *source,
        double tolerance,
        java::ArrayList<Vector3Dd> *normals,
        java::ArrayList<double> *constants);
    static bool insideShaft(
        const PatchMesh *candidate,
        const java::ArrayList<Vector3Dd> &normals,
        const java::ArrayList<double> &constants,
        double tolerance);
    static Polygon2D *unionInto(
        Polygon2D *accumulated,
        Polygon2D *added,
        WeilerAthertonPolygonClipper *clipper,
        bool *abandoned);
    static bool occluderPiece(
        const PatchMesh *receiver,
        const Vector3Dd &vertex,
        const PatchMesh *occluder,
        bool requireFacing,
        double tolerance,
        java::ArrayList<Vector2Dd> *piece);
    static Polygon2D *penumbraOuterBound(
        const PatchMesh *receiver,
        const SourcePolygon *source,
        const java::ArrayList<const PatchMesh *> &occluders,
        WeilerAthertonPolygonClipper *clipper,
        double tolerance,
        bool *abandoned);
    static Polygon2D *shadowFromVertex(
        const PatchMesh *receiver,
        const Vector3Dd &vertex,
        const java::ArrayList<const PatchMesh *> &occluders,
        WeilerAthertonPolygonClipper *clipper,
        double tolerance,
        bool *abandoned);
    static void addEdgeSegments(
        const Polygon2D &polygon,
        const Polygon2D &penumbra,
        const DiscontinuitySegment &model,
        double tolerance,
        java::ArrayList<DiscontinuitySegment> *segments);
    static void abandonPair(
        PatchMesh *receiver,
        const SourcePolygon *source,
        long firstSegment,
        DiscontinuityTable::UnclassifiedCause cause,
        java::ArrayList<DiscontinuitySegment> *segments);
    static void locateSource(
        PatchMesh *receiver,
        const SourcePolygon *source,
        const java::ArrayList<PatchMesh *> *meshes,
        const OccluderIndex *index,
        WeilerAthertonPolygonClipper *clipper,
        double tolerance,
        java::ArrayList<int> *candidates,
        java::ArrayList<int> *buffer,
        java::ArrayList<DiscontinuitySegment> *segments);
    static bool precedes(const DiscontinuitySegment &a, const DiscontinuitySegment &b, bool byStartX);
    static void sortSegments(java::ArrayList<DiscontinuitySegment> *segments, bool byStartX);
    static void finish(
        const PatchMesh *receiver,
        double tolerance,
        java::ArrayList<DiscontinuitySegment> *segments);

  public:
    /**
    @param index the boxes of the meshes, in their order
    @param withEvents false: the contact lines only
    */
    static void locate(
        PatchMesh *receiver,
        const java::ArrayList<PatchMesh *> *meshes,
        const java::ArrayList<SourcePolygon *> *sources,
        const OccluderIndex *index,
        bool withEvents,
        WeilerAthertonPolygonClipper *clipper);
};

#endif
