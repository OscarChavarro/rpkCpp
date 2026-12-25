#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/CentralProjection.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"

const double DiscontinuityLocator::RELATIVE_TOLERANCE = 1.0e-7;
const double DiscontinuityLocator::MINIMUM_PIECE_WIDTH = 1.0e-3;
const double DiscontinuityLocator::CLIPPER_MERGE_DISTANCE = 2.0e-4;

double
DiscontinuityLocator::planeDistance(const Vector3Dd &normal, double constant, const Vector3Dd &point) {
    return normal.dotProduct(point) + constant;
}

void
DiscontinuityLocator::patchPolygon(const PatchMesh *meshRef, ArrayList<Vector3Dd> *polygonRef) {
    polygonRef->clear();
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *patchRef = &meshRef->getFace();
    for ( int i = 0; i < patchRef->getNumberOfVertices(); i++ ) {
        polygonRef->add(patchRef->getPosition(i));
    }
}

void
DiscontinuityLocator::patchBox(const PatchMesh *meshRef, Vector3Dd *minimumRef, Vector3Dd *maximumRef) {
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *patchRef = &meshRef->getFace();
    *minimumRef = patchRef->getPosition(0);
    *maximumRef = *minimumRef;
    for ( int i = 1; i < patchRef->getNumberOfVertices(); i++ ) {
        const Vector3Dd &p = patchRef->getPosition(i);
        *minimumRef = Vector3Dd(
            Math::min(minimumRef->x(), p.x()), Math::min(minimumRef->y(), p.y()),
            Math::min(minimumRef->z(), p.z()));
        *maximumRef = Vector3Dd(
            Math::max(maximumRef->x(), p.x()), Math::max(maximumRef->y(), p.y()),
            Math::max(maximumRef->z(), p.z()));
    }
}

/**
Width estimate 2 area / perimeter, against MINIMUM_PIECE_WIDTH
*/
BOOLEAN
DiscontinuityLocator::isTooThin(const ArrayList<Vector2Dd> &polygon) {
    double perimeter = 0.0;
    const long n = polygon.size();
    for ( long i = 0; i < n; i++ ) {
        perimeter += polygon.get((i + 1) % n).subtract(polygon.get(i)).length();
    }
    return PlanarClipping::doubleSignedArea(polygon) < MINIMUM_PIECE_WIDTH * perimeter;
}

/**
Clips the segment to the patch and adds it, unless nothing is left or it
lies on the patch boundary
*/
void
DiscontinuityLocator::addSegment(
    const PatchMesh *receiverRef,
    const Vector2Dd &a,
    const Vector2Dd &b,
    const DiscontinuitySegment &model,
    double tolerance,
    ArrayList<DiscontinuitySegment> *segmentsRef)
{
    Vector2Dd start = a;
    Vector2Dd end = b;
    if ( !PlanarClipping::clipSegmentToConvex(receiverRef->getOutline(), &start, &end, 0.0) ) {
        return;
    }
    if ( end.subtract(start).length() <= tolerance
      || PlanarClipping::liesOnConvexBoundary(receiverRef->getOutline(), start, end, tolerance) ) {
        return;
    }
    segmentsRef->add(model.withEnds(start, end));
}

/**
D0: the lines where another patch touches or crosses the receiver plane, on
the front side of the receiver ([BAUM1991])
*/
void
DiscontinuityLocator::addContactSegments(
    const PatchMesh *receiverRef,
    const ArrayList<PatchMesh *> *meshesRef,
    const OccluderIndex *indexRef,
    double tolerance,
    ArrayList<int> *candidatesRef,
    ArrayList<int> *bufferRef,
    ArrayList<DiscontinuitySegment> *segmentsRef)
{
    const PatchFrame &frame = receiverRef->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    ArrayList<Vector3Dd> polygon;
    // A contact line lies on the receiver: only the patches whose box meets its box can give one
    Vector3Dd boxMinimum;
    Vector3Dd boxMaximum;
    patchBox(receiverRef, &boxMinimum, &boxMaximum);
    indexRef->query(boxMinimum, boxMaximum, tolerance, candidatesRef, bufferRef);
    for ( long c = 0; c < candidatesRef->size(); c++ ) {
        /// BORROW: element of `meshesRef`; valid in this function; never deleted here.
        const PatchMesh *otherRef = meshesRef->get(candidatesRef->get(c));
        if ( otherRef == receiverRef || otherRef->getFaceIndex() == receiverRef->getTwinFaceIndex() ) {
            continue;
        }
        patchPolygon(otherRef, &polygon);
        const long n = polygon.size();
        double distance[4];
        BOOLEAN front = FALSE;
        BOOLEAN allOn = TRUE;
        long i;
        for ( i = 0; i < n; i++ ) {
            distance[i] = planeDistance(normal, constant, polygon.get(i));
            front = front || distance[i] > tolerance;
            allOn = allOn && Math::abs(distance[i]) <= tolerance;
        }
        const DiscontinuitySegment model(Vector2Dd(), Vector2Dd(), DiscontinuitySegment::D0, 0, -1, otherRef->getIndex());
        // A coplanar patch continues the surface: no contact line
        if ( allOn || !front ) {
            continue;
        }
        // The points of the polygon on the plane: its vertices on it and its edge crossings
        ArrayList<Vector3Dd> points;
        for ( i = 0; i < n; i++ ) {
            const long j = (i + 1) % n;
            if ( Math::abs(distance[i]) <= tolerance ) {
                points.add(polygon.get(i));
            } else if ( Math::abs(distance[j]) > tolerance && (distance[i] > 0.0) != (distance[j] > 0.0) ) {
                const double u = distance[i] / (distance[i] - distance[j]);
                points.add(polygon.get(i).add(polygon.get(j).subtract(polygon.get(i)).multiply(u)));
            }
        }
        if ( points.size() < 2 ) {
            continue;
        }
        // The farthest pair (the polygon is convex: its section is a segment)
        long bestI = 0;
        long bestJ = 1;
        double best = -1.0;
        for ( i = 0; i < points.size(); i++ ) {
            for ( long j = i + 1; j < points.size(); j++ ) {
                const double d = points.get(i).distance(points.get(j));
                if ( d > best ) {
                    best = d;
                    bestI = i;
                    bestJ = j;
                }
            }
        }
        addSegment(receiverRef, frame.toPlane(points.get(bestI)), frame.toPlane(points.get(bestJ)), model, tolerance,
            segmentsRef);
    }
}

BOOLEAN
DiscontinuityLocator::isOccluder(
    const PatchMesh *receiverRef,
    const SourcePolygon *sourceRef,
    const PatchMesh *candidateRef,
    const Vector3Dd &boxMinimum,
    const Vector3Dd &boxMaximum,
    double tolerance)
{
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *patchRef = &candidateRef->getFace();
    if ( candidateRef == receiverRef
      || candidateRef->getFaceIndex() == receiverRef->getTwinFaceIndex()
      || candidateRef->getSourcePolygonIndex() == sourceRef->getIndex() ) {
        return FALSE;
    }
    const Vector3Dd &normal = receiverRef->getFrame().getNormal();
    const double constant = -normal.dotProduct(receiverRef->getFrame().getOrigin());
    BOOLEAN frontOfReceiver = FALSE;
    BOOLEAN frontOfSource = FALSE;
    BOOLEAN offSourcePlane = FALSE;
    double lo[3] = {0.0, 0.0, 0.0};
    double hi[3] = {0.0, 0.0, 0.0};
    int i;
    for ( i = 0; i < patchRef->getNumberOfVertices(); i++ ) {
        const Vector3Dd &p = patchRef->getPosition(i);
        frontOfReceiver = frontOfReceiver || planeDistance(normal, constant, p) > tolerance;
        const double sourceDistance = planeDistance(sourceRef->getNormal(), sourceRef->getConstant(), p);
        frontOfSource = frontOfSource || sourceDistance > tolerance;
        offSourcePlane = offSourcePlane || Math::abs(sourceDistance) > tolerance;
        for ( int k = 0; k < 3; k++ ) {
            const double c = p.component(k);
            lo[k] = i == 0 || c < lo[k] ? c : lo[k];
            hi[k] = i == 0 || c > hi[k] ? c : hi[k];
        }
    }
    if ( !frontOfReceiver || !frontOfSource || !offSourcePlane ) {
        return FALSE;
    }
    for ( int k = 0; k < 3; k++ ) {
        if ( hi[k] < boxMinimum.component(k) - tolerance || lo[k] > boxMaximum.component(k) + tolerance ) {
            return FALSE;
        }
    }
    // Facing some source vertex
    for ( i = 0; i < sourceRef->getNumberOfVertices(); i++ ) {
        if ( patchRef->getNormal().dotProduct(sourceRef->getVertex(i)) + patchRef->getPlaneConstant() > tolerance ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
The supporting planes of the convex hull of the source and the receiver
(the shaft of [HAIN1991], exact for two convex polygons): the planes
through an edge of one polygon and a vertex of the other that leave every
vertex of both on their negative side (within the tolerance). A non convex
source polygon only misses some hull planes: the shaft stays conservative.
The planes of the two polygons themselves are tested by isOccluder
*/
void
DiscontinuityLocator::shaftPlanes(
    const PatchMesh *receiverRef,
    const SourcePolygon *sourceRef,
    double tolerance,
    ArrayList<Vector3Dd> *normalsRef,
    ArrayList<double> *constantsRef)
{
    normalsRef->clear();
    constantsRef->clear();
    ArrayList<Vector3Dd> sourcePoints;
    ArrayList<Vector3Dd> receiverPoints;
    ArrayList<int> sourceNext;
    ArrayList<int> receiverNext;
    int i;
    for ( i = 0; i < sourceRef->getNumberOfVertices(); i++ ) {
        sourcePoints.add(sourceRef->getVertex(i));
        sourceNext.add(sourceRef->nextInLoop(i));
    }
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *patchRef = &receiverRef->getFace();
    for ( i = 0; i < patchRef->getNumberOfVertices(); i++ ) {
        receiverPoints.add(patchRef->getPosition(i));
        receiverNext.add((i + 1) % patchRef->getNumberOfVertices());
    }
    for ( int side = 0; side < 2; side++ ) {
        const ArrayList<Vector3Dd> &edges = side == 0 ? sourcePoints : receiverPoints;
        const ArrayList<int> &next = side == 0 ? sourceNext : receiverNext;
        const ArrayList<Vector3Dd> &apexes = side == 0 ? receiverPoints : sourcePoints;
        for ( long e = 0; e < edges.size(); e++ ) {
            const Vector3Dd &a = edges.get(e);
            const Vector3Dd edge = edges.get(next.get(e)).subtract(a);
            for ( long v = 0; v < apexes.size(); v++ ) {
                Vector3Dd normal = edge.crossProduct(apexes.get(v).subtract(a));
                const double length = normal.length();
                if ( length <= tolerance * edge.length() ) {
                    continue;
                }
                normal = normal.multiply(1.0 / length);
                const double constant = -normal.dotProduct(a);
                BOOLEAN below = TRUE;
                BOOLEAN above = TRUE;
                for ( int k = 0; k < 2 && (below || above); k++ ) {
                    const ArrayList<Vector3Dd> &points = k == 0 ? sourcePoints : receiverPoints;
                    for ( long i = 0; i < points.size(); i++ ) {
                        const double distance = planeDistance(normal, constant, points.get(i));
                        below = below && distance <= tolerance;
                        above = above && distance >= -tolerance;
                    }
                }
                if ( below ) {
                    normalsRef->add(normal);
                    constantsRef->add(constant);
                } else if ( above ) {
                    normalsRef->add(normal.multiply(-1.0));
                    constantsRef->add(-constant);
                }
            }
        }
    }
}

/**
False when every vertex of the candidate lies beyond one shaft plane: it
cuts no segment from the source to the receiver
*/
BOOLEAN
DiscontinuityLocator::insideShaft(
    const PatchMesh *candidateRef,
    const ArrayList<Vector3Dd> &normals,
    const ArrayList<double> &constants,
    double tolerance)
{
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *patchRef = &candidateRef->getFace();
    for ( long p = 0; p < normals.size(); p++ ) {
        BOOLEAN beyond = TRUE;
        for ( int i = 0; i < patchRef->getNumberOfVertices() && beyond; i++ ) {
            beyond = planeDistance(normals.get(p), constants.get(p), patchRef->getPosition(i)) > tolerance;
        }
        if ( beyond ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
The polygon cleaned for the clipper (see PlanarClipping::sanitizePolygon),
taking it; null when nothing is left
*/
Polygon2D *
DiscontinuityLocator::sanitized(Polygon2D *polygon) {
    if ( polygon == NULL ) {
        return NULL;
    }
    /// OWN: deleted in this function, returned to the caller.
    Polygon2D *clean = new Polygon2D();
    PlanarClipping::sanitizePolygon(*polygon, CLIPPER_MERGE_DISTANCE, MINIMUM_PIECE_WIDTH, clean);
    delete polygon;
    if ( !PlanarClipping::hasArea(*clean) ) {
        delete clean;
        return NULL;
    }
    return clean;
}

/**
Union of two polygons, taking both. Either may be null
*/
Polygon2D *
DiscontinuityLocator::unionInto(
    Polygon2D *accumulated,
    Polygon2D *added,
    WeilerAthertonPolygonClipper *clipperRef,
    BOOLEAN *abandonedRef)
{
    if ( accumulated == NULL ) {
        return added;
    }
    if ( added == NULL ) {
        return accumulated;
    }
    /// OWN: deleted in this function.
    Polygon2D *result = new Polygon2D();
    clipperRef->unionPolygons(accumulated, added, result);
    if ( clipperRef->isLastClipAbandoned() ) {
        *abandonedRef = TRUE;
    }
    delete accumulated;
    delete added;
    return sanitized(result);
}

/**
The part of the occluder between the receiver plane and the plane through
the source vertex parallel to it, projected from the vertex onto the
receiver, in its frame, clipped to the receiver and counter clockwise.
False when nothing is left, or when the occluder must face the vertex and
does not
*/
BOOLEAN
DiscontinuityLocator::occluderPiece(
    const PatchMesh *receiverRef,
    const Vector3Dd &vertex,
    const PatchMesh *occluderRef,
    BOOLEAN requireFacing,
    double tolerance,
    ArrayList<Vector2Dd> *pieceRef)
{
    pieceRef->clear();
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *patchRef = &occluderRef->getFace();
    if ( requireFacing && patchRef->getNormal().dotProduct(vertex) + patchRef->getPlaneConstant() <= tolerance ) {
        return FALSE;
    }
    const PatchFrame &frame = receiverRef->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    const double vertexDistance = planeDistance(normal, constant, vertex);
    ArrayList<Vector3Dd> polygon;
    ArrayList<Vector3Dd> clipped;
    ArrayList<Vector3Dd> between;
    patchPolygon(occluderRef, &polygon);
    CentralProjection::clipByPlane(polygon, normal, constant, 0.0, &clipped);
    CentralProjection::clipByPlane(clipped, normal.multiply(-1.0), -constant + vertexDistance, tolerance, &between);
    if ( between.size() < 3 ) {
        return FALSE;
    }
    ArrayList<Vector2Dd> projected;
    for ( long i = 0; i < between.size(); i++ ) {
        projected.add(frame.toPlane(CentralProjection::project(vertex, between.get(i), normal, constant)));
    }
    PlanarClipping::makeCounterClockwise(&projected);
    PlanarClipping::clipToConvex(projected, receiverRef->getOutline(), pieceRef);
    return pieceRef->size() >= 3;
}

/**
S_v: the union of the occluders projected from the source vertex onto the
receiver plane, clipped to the receiver, or null when it is empty. Its edges
are the VE events of the vertex
*/
Polygon2D *
DiscontinuityLocator::shadowFromVertex(
    const PatchMesh *receiverRef,
    const Vector3Dd &vertex,
    const ArrayList<const PatchMesh *> &occluders,
    WeilerAthertonPolygonClipper *clipperRef,
    double tolerance,
    BOOLEAN *abandonedRef)
{
    /// OWN: union of the pieces; returned to the caller, or deleted here when it has no area.
    Polygon2D *shadow = NULL;
    ArrayList<Vector2Dd> onReceiver;
    for ( long o = 0; o < occluders.size(); o++ ) {
        if ( !occluderPiece(receiverRef, vertex, occluders.get(o), TRUE, tolerance, &onReceiver)
          || isTooThin(onReceiver) ) {
            continue;
        }
        /// OWN: deleted in this function.
        Polygon2D *piece = new Polygon2D();
        PlanarClipping::setPolygon(onReceiver, piece);
        shadow = unionInto(shadow, sanitized(piece), clipperRef, abandonedRef);
    }
    if ( shadow != NULL && !PlanarClipping::hasArea(*shadow) ) {
        delete shadow;
        shadow = NULL;
    }
    return shadow;
}

/**
A region that contains the penumbra and the umbra of the source on the
receiver (doc/discontinuityMeshing.md, decision 15): the union, over the
occluder patches (convex), of the convex hull of the occluder projected from
every source vertex in front of the receiver, whatever the side the occluder
faces. The shadow of a convex occluder from any point of the convex hull of
the source lies in that hull. The union of the vertex shadows S_v alone
misses the part of a penumbra between them when the source is large or the
occluder near. A point outside it sees the whole source. Null when empty
*/
Polygon2D *
DiscontinuityLocator::penumbraOuterBound(
    const PatchMesh *receiverRef,
    const SourcePolygon *sourceRef,
    const ArrayList<const PatchMesh *> &occluders,
    WeilerAthertonPolygonClipper *clipperRef,
    double tolerance,
    BOOLEAN *abandonedRef)
{
    const PatchFrame &frame = receiverRef->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    /// OWN: union of the regions; returned to the caller, who deletes it.
    Polygon2D *bound = NULL;
    ArrayList<Vector2Dd> piece;
    ArrayList<Vector2Dd> points;
    ArrayList<Vector2Dd> hull;
    ArrayList<Vector2Dd> onReceiver;
    for ( long o = 0; o < occluders.size() && !*abandonedRef; o++ ) {
        points.clear();
        for ( int i = 0; i < sourceRef->getNumberOfVertices(); i++ ) {
            const Vector3Dd &vertex = sourceRef->getVertex(i);
            if ( planeDistance(normal, constant, vertex) > tolerance
              && occluderPiece(receiverRef, vertex, occluders.get(o), FALSE, tolerance, &piece) ) {
                for ( long k = 0; k < piece.size(); k++ ) {
                    points.add(piece.get(k));
                }
            }
        }
        PlanarClipping::convexHull(points, &hull);
        if ( hull.size() < 3 ) {
            continue;
        }
        PlanarClipping::clipToConvex(hull, receiverRef->getOutline(), &onReceiver);
        if ( onReceiver.size() >= 3 ) {
            /// OWN: deleted in this function.
            Polygon2D *region = new Polygon2D();
            PlanarClipping::setPolygon(onReceiver, region);
            bound = unionInto(bound, sanitized(region), clipperRef, abandonedRef);
        }
    }
    return bound;
}

/**
The edges of the polygon, clipped to the closed penumbra
*/
void
DiscontinuityLocator::addEdgeSegments(
    const Polygon2D &polygon,
    const Polygon2D &penumbra,
    const DiscontinuitySegment &model,
    double tolerance,
    ArrayList<DiscontinuitySegment> *segmentsRef)
{
    ArrayList<Vector2Dd> pieces;
    for ( long l = 0; l < polygon.getLoops().size(); l++ ) {
        const ArrayList<Vertex2D> &loop = polygon.getLoops().get(l)->getVertices();
        const long n = loop.size();
        if ( n < 3 ) {
            continue;
        }
        for ( long i = 0; i < n; i++ ) {
            pieces.clear();
            PlanarClipping::clipSegmentToClosedPolygon(
                penumbra,
                Vector2Dd(loop.get(i).getX(), loop.get(i).getY()),
                Vector2Dd(loop.get((i + 1) % n).getX(), loop.get((i + 1) % n).getY()),
                tolerance,
                &pieces);
            for ( long k = 0; k + 1 < pieces.size(); k += 2 ) {
                segmentsRef->add(model.withEnds(pieces.get(k), pieces.get(k + 1)));
            }
        }
    }
}

/**
Rolls the segments of an abandoned pair back and leaves it unclassified
*/
void
DiscontinuityLocator::abandonPair(
    PatchMesh *receiverRef,
    const SourcePolygon *sourceRef,
    long firstSegment,
    DiscontinuityTable::UnclassifiedCause cause,
    ArrayList<DiscontinuitySegment> *segmentsRef)
{
    while ( segmentsRef->size() > firstSegment ) {
        segmentsRef->remove(segmentsRef->size() - 1);
    }
    receiverRef->getDiscontinuitiesForUpdate()->setUnclassified(sourceRef->getIndex(), cause);
}

void
DiscontinuityLocator::locateSource(
    PatchMesh *receiverRef,
    const SourcePolygon *sourceRef,
    const ArrayList<PatchMesh *> *meshesRef,
    const OccluderIndex *indexRef,
    WeilerAthertonPolygonClipper *clipperRef,
    double tolerance,
    ArrayList<int> *candidatesRef,
    ArrayList<int> *bufferRef,
    ArrayList<DiscontinuitySegment> *segmentsRef)
{
    const PatchFrame &frame = receiverRef->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *receiverPatchRef = &receiverRef->getFace();
    if ( receiverRef->getSourcePolygonIndex() == sourceRef->getIndex() ) {
        return;
    }

    // Facing each other
    BOOLEAN sourceInFront = FALSE;
    int i;
    for ( i = 0; i < sourceRef->getNumberOfVertices(); i++ ) {
        sourceInFront = sourceInFront || planeDistance(normal, constant, sourceRef->getVertex(i)) > tolerance;
    }
    BOOLEAN receiverInFront = FALSE;
    Vector3Dd boxMinimum = sourceRef->getMinimum();
    Vector3Dd boxMaximum = sourceRef->getMaximum();
    for ( i = 0; i < receiverPatchRef->getNumberOfVertices(); i++ ) {
        const Vector3Dd &p = receiverPatchRef->getPosition(i);
        receiverInFront = receiverInFront
            || planeDistance(sourceRef->getNormal(), sourceRef->getConstant(), p) > tolerance;
        boxMinimum = Vector3Dd(
            Math::min(boxMinimum.x(), p.x()), Math::min(boxMinimum.y(), p.y()),
            Math::min(boxMinimum.z(), p.z()));
        boxMaximum = Vector3Dd(
            Math::max(boxMaximum.x(), p.x()), Math::max(boxMaximum.y(), p.y()),
            Math::max(boxMaximum.z(), p.z()));
    }
    if ( !sourceInFront || !receiverInFront ) {
        return;
    }

    // The candidates are the patches whose box meets the box of the source
    // and the receiver (isOccluder rejects the others anyway), in patch order
    indexRef->query(boxMinimum, boxMaximum, tolerance, candidatesRef, bufferRef);
    ArrayList<Vector3Dd> shaftNormals;
    ArrayList<double> shaftConstants;
    shaftPlanes(receiverRef, sourceRef, tolerance, &shaftNormals, &shaftConstants);
    ArrayList<const PatchMesh *> occluders;
    for ( long c = 0; c < candidatesRef->size(); c++ ) {
        /// BORROW: element of `meshesRef`; valid in this function; never deleted here.
        const PatchMesh *candidateRef = meshesRef->get(candidatesRef->get(c));
        if ( isOccluder(receiverRef, sourceRef, candidateRef, boxMinimum, boxMaximum, tolerance)
          && insideShaft(candidateRef, shaftNormals, shaftConstants, tolerance) ) {
            occluders.add(candidateRef);
        }
    }
    if ( occluders.size() == 0 ) {
        return;
    }
    // Budget: the clipping work grows with the occluders; beyond it the pair is left to the shadow rays
    const long firstSegment = segmentsRef->size();
    if ( occluders.size() > MAXIMUM_OCCLUDERS_PER_PAIR ) {
        abandonPair(receiverRef, sourceRef, firstSegment, DiscontinuityTable::TOO_MANY_OCCLUDERS, segmentsRef);
        return;
    }

    // S_v of every source vertex in front of the receiver
    BOOLEAN abandoned = FALSE;
    ArrayList<Polygon2D *> shadows; // Null where the vertex sees the whole receiver
    ArrayList<int> shadowVertices;
    for ( i = 0; i < sourceRef->getNumberOfVertices() && !abandoned; i++ ) {
        if ( planeDistance(normal, constant, sourceRef->getVertex(i)) <= tolerance ) {
            continue;
        }
        /// OWN: kept in the list `shadows`; deleted in this function.
        Polygon2D *shadow = shadowFromVertex(receiverRef, sourceRef->getVertex(i), occluders, clipperRef, tolerance, &abandoned);
        shadows.add(shadow);
        shadowVertices.add(i);
    }

    // Umbra: hidden from every source vertex. Its boundary is made of edges of
    // the S_v, which are VE segments
    BOOLEAN someVertexSeesAll = FALSE;
    long k;
    for ( k = 0; k < shadows.size(); k++ ) {
        someVertexSeesAll = someVertexSeesAll || shadows.get(k) == NULL;
    }
    /// OWN: deleted in this function, handed to `umbra`.
    Polygon2D *umbra = new Polygon2D();
    if ( !abandoned && !someVertexSeesAll && shadows.size() > 0 ) {
        PlanarClipping::copyPolygon(*shadows.get(0), umbra);
        for ( long k = 1; k < shadows.size() && PlanarClipping::hasArea(*umbra) && !abandoned; k++ ) {
            /// OWN: deleted in this function.
            Polygon2D *inner = new Polygon2D();
            /// OWN: deleted in this function.
            Polygon2D *outer = new Polygon2D();
            clipperRef->clipPolygons(shadows.get(k), umbra, inner, outer);
            abandoned = abandoned || clipperRef->isLastClipAbandoned();
            delete umbra;
            delete outer;
            umbra = sanitized(inner);
            if ( umbra == NULL ) {
                umbra = new Polygon2D();
            }
        }
    }
    // The outer boundary of the penumbra, on the safe side
    /// OWN: deleted in this function.
    Polygon2D *all = NULL;
    if ( !abandoned ) {
        all = penumbraOuterBound(receiverRef, sourceRef, occluders, clipperRef, tolerance, &abandoned);
    }

    if ( abandoned ) {
        delete umbra;
        delete all;
        for ( long k = 0; k < shadows.size(); k++ ) {
            delete shadows.get(k);
        }
        receiverRef->getDiscontinuitiesForUpdate()->setUnclassified(
            sourceRef->getIndex(), DiscontinuityTable::CLIP_ABANDONED);
        return;
    }
    if ( all == NULL ) {
        // The occluders cast no shadow on the receiver
        delete umbra;
        for ( long k = 0; k < shadows.size(); k++ ) {
            delete shadows.get(k);
        }
        return;
    }

    /// OWN: deleted in this function, handed to `penumbra`.
    Polygon2D *penumbra = new Polygon2D();
    if ( PlanarClipping::hasArea(*umbra) ) {
        /// OWN: deleted in this function.
        Polygon2D *inner = new Polygon2D();
        /// OWN: deleted in this function.
        Polygon2D *outer = new Polygon2D();
        clipperRef->clipPolygons(umbra, all, inner, outer);
        abandoned = clipperRef->isLastClipAbandoned();
        delete inner;
        /// OWN: deleted in this function.
        Polygon2D *clean = sanitized(outer);
        if ( clean != NULL ) {
            PlanarClipping::copyPolygon(*clean, penumbra);
            delete clean;
        }
    } else {
        PlanarClipping::copyPolygon(*all, penumbra);
    }
    delete all;
    if ( abandoned ) {
        delete umbra;
        delete penumbra;
        for ( long k = 0; k < shadows.size(); k++ ) {
            delete shadows.get(k);
        }
        receiverRef->getDiscontinuitiesForUpdate()->setUnclassified(
            sourceRef->getIndex(), DiscontinuityTable::CLIP_ABANDONED);
        return;
    }

    // VE events: the edges of every S_v in the closed penumbra
    for ( k = 0; k < shadows.size(); k++ ) {
        if ( shadows.get(k) != NULL ) {
            const DiscontinuitySegment model(Vector2Dd(), Vector2Dd(), DiscontinuitySegment::VE,
                sourceRef->getLevel(), sourceRef->getIndex(), shadowVertices.get(k));
            addEdgeSegments(*shadows.get(k), *penumbra, model, tolerance, segmentsRef);
        }
        delete shadows.get(k);
    }

    // EV events: the source projected through every occluder vertex between it and the receiver
    ArrayList<Vector2Dd> pieces;
    for ( long o = 0; o < occluders.size(); o++ ) {
        /// BORROW: `getFace`; valid in this function; never deleted here.
        const PlanarFace *patchRef = &occluders.get(o)->getFace();
        const DiscontinuitySegment model(Vector2Dd(), Vector2Dd(), DiscontinuitySegment::EV,
            sourceRef->getLevel(), sourceRef->getIndex(), occluders.get(o)->getIndex());
        for ( int j = 0; j < patchRef->getNumberOfVertices(); j++ ) {
            const Vector3Dd &w = patchRef->getPosition(j);
            const double wDistance = planeDistance(normal, constant, w);
            if ( wDistance <= tolerance
              || planeDistance(sourceRef->getNormal(), sourceRef->getConstant(), w) <= tolerance ) {
                continue;
            }
            BOOLEAN sourceBeyond = TRUE;
            int i;
            for ( i = 0; i < sourceRef->getNumberOfVertices(); i++ ) {
                sourceBeyond = sourceBeyond
                    && planeDistance(normal, constant, sourceRef->getVertex(i)) > wDistance + tolerance;
            }
            if ( !sourceBeyond ) {
                continue;
            }
            for ( i = 0; i < sourceRef->getNumberOfVertices(); i++ ) {
                Vector2Dd a = frame.toPlane(CentralProjection::project(sourceRef->getVertex(i), w, normal, constant));
                Vector2Dd b = frame.toPlane(
                    CentralProjection::project(sourceRef->getVertex(sourceRef->nextInLoop(i)), w, normal, constant));
                if ( !PlanarClipping::clipSegmentToConvex(receiverRef->getOutline(), &a, &b, 0.0) ) {
                    continue;
                }
                pieces.clear();
                PlanarClipping::clipSegmentToClosedPolygon(*penumbra, a, b, tolerance, &pieces);
                for ( long k = 0; k + 1 < pieces.size(); k += 2 ) {
                    segmentsRef->add(model.withEnds(pieces.get(k), pieces.get(k + 1)));
                }
            }
        }
        // Budget: the segments of the pair
        if ( segmentsRef->size() - firstSegment > MAXIMUM_EVENT_SEGMENTS_PER_PAIR ) {
            delete umbra;
            delete penumbra;
            abandonPair(receiverRef, sourceRef, firstSegment, DiscontinuityTable::TOO_MANY_SEGMENTS, segmentsRef);
            return;
        }
    }

    receiverRef->getDiscontinuitiesForUpdate()->setRegions(sourceRef->getIndex(), new ShadowRegions(umbra, penumbra));
}

/**
Drops the degenerate segments and the ones on the patch boundary, merges the
collinear overlapping ones (keeping the data of the first in canonical
order) and sorts them in canonical order
*/
void
DiscontinuityLocator::finish(
    const PatchMesh *receiverRef,
    double tolerance,
    ArrayList<DiscontinuitySegment> *segmentsRef)
{
    ArrayList<DiscontinuitySegment> kept;
    long i;
    for ( i = 0; i < segmentsRef->size(); i++ ) {
        const DiscontinuitySegment &s = segmentsRef->get(i);
        Vector2Dd a = s.getStart();
        Vector2Dd b = s.getEnd();
        if ( b.x() < a.x() || (b.x() == a.x() && b.y() < a.y()) ) {
            const Vector2Dd t = a;
            a = b;
            b = t;
        }
        if ( b.subtract(a).length() <= tolerance
          || PlanarClipping::liesOnConvexBoundary(receiverRef->getOutline(), a, b, tolerance) ) {
            continue;
        }
        kept.add(s.withEnds(a, b));
    }

    // Sweep in the order of the smaller x: a segment absorbs the later ones on its line that overlap it
    // (they start before its end), until none is left; the absorbed ones are marked, not removed
    sortSegments(&kept, TRUE);
    ArrayList<BOOLEAN> removed;
    for ( i = 0; i < kept.size(); i++ ) {
        removed.add(FALSE);
    }
    for ( i = 0; i < kept.size(); i++ ) {
        if ( removed.get(i) ) {
            continue;
        }
        BOOLEAN merged = TRUE;
        while ( merged ) {
            merged = FALSE;
            const Vector2Dd a = kept.get(i).getStart();
            const Vector2Dd d = kept.get(i).getEnd().subtract(a);
            const double length = d.length();
            const Vector2Dd u = d.multiply(1.0 / length);
            const double reach = kept.get(i).getEnd().x() + tolerance;
            for ( long j = i + 1; j < kept.size() && kept.get(j).getStart().x() <= reach; j++ ) {
                if ( removed.get(j) ) {
                    continue;
                }
                const Vector2Dd p = kept.get(j).getStart().subtract(a);
                const Vector2Dd q = kept.get(j).getEnd().subtract(a);
                if ( Math::abs(u.x() * p.y() - u.y() * p.x()) > tolerance
                  || Math::abs(u.x() * q.y() - u.y() * q.x()) > tolerance ) {
                    continue;
                }
                const double tp = u.x() * p.x() + u.y() * p.y();
                const double tq = u.x() * q.x() + u.y() * q.y();
                const double lo = Math::min(tp, tq);
                const double hi = Math::max(tp, tq);
                if ( lo > length + tolerance || hi < -tolerance ) {
                    continue;
                }
                const double startParameter = Math::min(0.0, lo);
                const double endParameter = Math::max(length, hi);
                const DiscontinuitySegment &first =
                    kept.get(i).compareTo(kept.get(j)) <= 0 ? kept.get(i) : kept.get(j);
                const DiscontinuitySegment joined =
                    first.withEnds(a.add(u.multiply(startParameter)), a.add(u.multiply(endParameter)));
                kept.set(i, joined);
                removed.set(j, TRUE);
                merged = TRUE;
                break;
            }
        }
    }
    ArrayList<DiscontinuitySegment> compact;
    for ( i = 0; i < kept.size(); i++ ) {
        if ( !removed.get(i) ) {
            compact.add(kept.get(i));
        }
    }

    // Canonical order
    sortSegments(&compact, FALSE);
    kept.clear();
    for ( i = 0; i < compact.size(); i++ ) {
        kept.add(compact.get(i));
    }
    segmentsRef->clear();
    for ( i = 0; i < kept.size(); i++ ) {
        segmentsRef->add(kept.get(i));
    }
}

BOOLEAN
DiscontinuityLocator::precedes(const DiscontinuitySegment &a, const DiscontinuitySegment &b, BOOLEAN byStartX) {
    if ( byStartX && a.getStart().x() != b.getStart().x() ) {
        return a.getStart().x() < b.getStart().x();
    }
    return a.compareTo(b) < 0;
}

/**
Stable merge sort, by the x of the start then the canonical order, or by
the canonical order only
*/
void
DiscontinuityLocator::sortSegments(ArrayList<DiscontinuitySegment> *segmentsRef, BOOLEAN byStartX) {
    const long n = segmentsRef->size();
    ArrayList<DiscontinuitySegment> buffer;
    for ( long i = 0; i < n; i++ ) {
        buffer.add(segmentsRef->get(i));
    }
    /// BORROW: `toRef`, parameter `segmentsRef`; valid in this function; never deleted here.
    ArrayList<DiscontinuitySegment> *fromRef = segmentsRef;
    /// BORROW: `swapRef`, `buffer`; valid in this function; never deleted here.
    ArrayList<DiscontinuitySegment> *toRef = &buffer;
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long low = 0; low < n; low += 2 * width ) {
            const long middle = low + width < n ? low + width : n;
            const long high = low + 2 * width < n ? low + 2 * width : n;
            long i = low;
            long j = middle;
            for ( long k = low; k < high; k++ ) {
                if ( i < middle && (j >= high || !precedes(fromRef->get(j), fromRef->get(i), byStartX)) ) {
                    toRef->set(k, fromRef->get(i++));
                } else {
                    toRef->set(k, fromRef->get(j++));
                }
            }
        }
        /// BORROW: `fromRef`; valid in this function; never deleted here.
        ArrayList<DiscontinuitySegment> *swapRef = fromRef;
        fromRef = toRef;
        toRef = swapRef;
    }
    if ( fromRef != segmentsRef ) {
        for ( long i = 0; i < n; i++ ) {
            segmentsRef->set(i, fromRef->get(i));
        }
    }
}

void
DiscontinuityLocator::locate(
    PatchMesh *receiverRef,
    const ArrayList<PatchMesh *> *meshesRef,
    const ArrayList<SourcePolygon *> *sourcesRef,
    const OccluderIndex *indexRef,
    BOOLEAN withEvents,
    WeilerAthertonPolygonClipper *clipperRef)
{
    const double tolerance = RELATIVE_TOLERANCE * receiverRef->getSize();
    ArrayList<DiscontinuitySegment> segments;
    ArrayList<int> candidates;
    ArrayList<int> buffer;
    addContactSegments(receiverRef, meshesRef, indexRef, tolerance, &candidates, &buffer, &segments);
    if ( withEvents ) {
        for ( long s = 0; s < sourcesRef->size(); s++ ) {
            locateSource(receiverRef, sourcesRef->get(s), meshesRef, indexRef, clipperRef, tolerance, &candidates, &buffer,
                &segments);
        }
    }
    finish(receiverRef, tolerance, &segments);
    receiverRef->getDiscontinuitiesForUpdate()->setSegments(segments);
}
