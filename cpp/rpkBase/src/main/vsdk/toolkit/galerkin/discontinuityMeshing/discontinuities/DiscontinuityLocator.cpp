#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/DiscontinuityLocator.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/CentralProjection.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"

double
DiscontinuityLocator::planeDistance(const Vector3Dd &normal, double constant, const Vector3Dd &point) {
    return normal.dotProduct(point) + constant;
}

void
DiscontinuityLocator::patchPolygon(const PatchMesh *mesh, java::ArrayList<Vector3Dd> *polygon) {
    polygon->clear();
    const Patch *patch = mesh->getPatch();
    for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
        polygon->add(*patch->getVertices()[i]->point);
    }
}

void
DiscontinuityLocator::patchBox(const PatchMesh *mesh, Vector3Dd *minimum, Vector3Dd *maximum) {
    const Patch *patch = mesh->getPatch();
    *minimum = *patch->getVertices()[0]->point;
    *maximum = *minimum;
    for ( int i = 1; i < patch->getNumberOfVertices(); i++ ) {
        const Vector3Dd &p = *patch->getVertices()[i]->point;
        *minimum = Vector3Dd(
            java::Math::min(minimum->x(), p.x()), java::Math::min(minimum->y(), p.y()),
            java::Math::min(minimum->z(), p.z()));
        *maximum = Vector3Dd(
            java::Math::max(maximum->x(), p.x()), java::Math::max(maximum->y(), p.y()),
            java::Math::max(maximum->z(), p.z()));
    }
}

/**
Width estimate 2 area / perimeter, against MINIMUM_PIECE_WIDTH
*/
bool
DiscontinuityLocator::isTooThin(const java::ArrayList<Vector2Dd> &polygon) {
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
    const PatchMesh *receiver,
    const Vector2Dd &a,
    const Vector2Dd &b,
    const DiscontinuitySegment &model,
    double tolerance,
    java::ArrayList<DiscontinuitySegment> *segments)
{
    Vector2Dd start = a;
    Vector2Dd end = b;
    if ( !PlanarClipping::clipSegmentToConvex(receiver->getOutline(), &start, &end, 0.0) ) {
        return;
    }
    if ( end.subtract(start).length() <= tolerance
      || PlanarClipping::liesOnConvexBoundary(receiver->getOutline(), start, end, tolerance) ) {
        return;
    }
    segments->add(model.withEnds(start, end));
}

/**
D0: the lines where another patch touches or crosses the receiver plane, on
the front side of the receiver ([BAUM1991])
*/
void
DiscontinuityLocator::addContactSegments(
    const PatchMesh *receiver,
    const java::ArrayList<PatchMesh *> *meshes,
    const OccluderIndex *index,
    double tolerance,
    java::ArrayList<int> *candidates,
    java::ArrayList<int> *buffer,
    java::ArrayList<DiscontinuitySegment> *segments)
{
    const PatchFrame &frame = receiver->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    const Patch *receiverPatch = receiver->getPatch();
    java::ArrayList<Vector3Dd> polygon;
    // A contact line lies on the receiver: only the patches whose box meets its box can give one
    Vector3Dd boxMinimum;
    Vector3Dd boxMaximum;
    patchBox(receiver, &boxMinimum, &boxMaximum);
    index->query(boxMinimum, boxMaximum, tolerance, candidates, buffer);
    for ( long c = 0; c < candidates->size(); c++ ) {
        const PatchMesh *other = meshes->get(candidates->get(c));
        if ( other == receiver || other->getPatch() == receiverPatch->getTwin() ) {
            continue;
        }
        patchPolygon(other, &polygon);
        const long n = polygon.size();
        double distance[4];
        bool front = false;
        bool allOn = true;
        for ( long i = 0; i < n; i++ ) {
            distance[i] = planeDistance(normal, constant, polygon.get(i));
            front = front || distance[i] > tolerance;
            allOn = allOn && java::Math::abs(distance[i]) <= tolerance;
        }
        const DiscontinuitySegment model(Vector2Dd(), Vector2Dd(), DiscontinuitySegment::D0, 0, -1, other->getIndex());
        // A coplanar patch continues the surface: no contact line
        if ( allOn || !front ) {
            continue;
        }
        // The points of the polygon on the plane: its vertices on it and its edge crossings
        java::ArrayList<Vector3Dd> points;
        for ( long i = 0; i < n; i++ ) {
            const long j = (i + 1) % n;
            if ( java::Math::abs(distance[i]) <= tolerance ) {
                points.add(polygon.get(i));
            } else if ( java::Math::abs(distance[j]) > tolerance && (distance[i] > 0.0) != (distance[j] > 0.0) ) {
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
        for ( long i = 0; i < points.size(); i++ ) {
            for ( long j = i + 1; j < points.size(); j++ ) {
                const double d = points.get(i).distance(points.get(j));
                if ( d > best ) {
                    best = d;
                    bestI = i;
                    bestJ = j;
                }
            }
        }
        addSegment(receiver, frame.toPlane(points.get(bestI)), frame.toPlane(points.get(bestJ)), model, tolerance,
            segments);
    }
}

bool
DiscontinuityLocator::isOccluder(
    const PatchMesh *receiver,
    const SourcePolygon *source,
    const PatchMesh *candidate,
    const Vector3Dd &boxMinimum,
    const Vector3Dd &boxMaximum,
    double tolerance)
{
    const Patch *patch = candidate->getPatch();
    if ( candidate == receiver
      || patch == receiver->getPatch()->getTwin()
      || candidate->getSourcePolygonIndex() == source->getIndex() ) {
        return false;
    }
    const Vector3Dd &normal = receiver->getFrame().getNormal();
    const double constant = -normal.dotProduct(receiver->getFrame().getOrigin());
    bool frontOfReceiver = false;
    bool frontOfSource = false;
    bool offSourcePlane = false;
    double lo[3] = {0.0, 0.0, 0.0};
    double hi[3] = {0.0, 0.0, 0.0};
    for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
        const Vector3Dd &p = *patch->getVertices()[i]->point;
        frontOfReceiver = frontOfReceiver || planeDistance(normal, constant, p) > tolerance;
        const double sourceDistance = planeDistance(source->getNormal(), source->getConstant(), p);
        frontOfSource = frontOfSource || sourceDistance > tolerance;
        offSourcePlane = offSourcePlane || java::Math::abs(sourceDistance) > tolerance;
        for ( int k = 0; k < 3; k++ ) {
            const double c = p.component(k);
            lo[k] = i == 0 || c < lo[k] ? c : lo[k];
            hi[k] = i == 0 || c > hi[k] ? c : hi[k];
        }
    }
    if ( !frontOfReceiver || !frontOfSource || !offSourcePlane ) {
        return false;
    }
    for ( int k = 0; k < 3; k++ ) {
        if ( hi[k] < boxMinimum.component(k) - tolerance || lo[k] > boxMaximum.component(k) + tolerance ) {
            return false;
        }
    }
    // Facing some source vertex
    for ( int i = 0; i < source->getNumberOfVertices(); i++ ) {
        if ( patch->getNormal().dotProduct(source->getVertex(i)) + patch->getPlaneConstant() > tolerance ) {
            return true;
        }
    }
    return false;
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
    const PatchMesh *receiver,
    const SourcePolygon *source,
    double tolerance,
    java::ArrayList<Vector3Dd> *normals,
    java::ArrayList<double> *constants)
{
    normals->clear();
    constants->clear();
    java::ArrayList<Vector3Dd> sourcePoints;
    java::ArrayList<Vector3Dd> receiverPoints;
    java::ArrayList<int> sourceNext;
    java::ArrayList<int> receiverNext;
    for ( int i = 0; i < source->getNumberOfVertices(); i++ ) {
        sourcePoints.add(source->getVertex(i));
        sourceNext.add(source->nextInLoop(i));
    }
    const Patch *patch = receiver->getPatch();
    for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
        receiverPoints.add(*patch->getVertices()[i]->point);
        receiverNext.add((i + 1) % patch->getNumberOfVertices());
    }
    for ( int side = 0; side < 2; side++ ) {
        const java::ArrayList<Vector3Dd> &edges = side == 0 ? sourcePoints : receiverPoints;
        const java::ArrayList<int> &next = side == 0 ? sourceNext : receiverNext;
        const java::ArrayList<Vector3Dd> &apexes = side == 0 ? receiverPoints : sourcePoints;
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
                bool below = true;
                bool above = true;
                for ( int k = 0; k < 2 && (below || above); k++ ) {
                    const java::ArrayList<Vector3Dd> &points = k == 0 ? sourcePoints : receiverPoints;
                    for ( long i = 0; i < points.size(); i++ ) {
                        const double distance = planeDistance(normal, constant, points.get(i));
                        below = below && distance <= tolerance;
                        above = above && distance >= -tolerance;
                    }
                }
                if ( below ) {
                    normals->add(normal);
                    constants->add(constant);
                } else if ( above ) {
                    normals->add(normal.multiply(-1.0));
                    constants->add(-constant);
                }
            }
        }
    }
}

/**
False when every vertex of the candidate lies beyond one shaft plane: it
cuts no segment from the source to the receiver
*/
bool
DiscontinuityLocator::insideShaft(
    const PatchMesh *candidate,
    const java::ArrayList<Vector3Dd> &normals,
    const java::ArrayList<double> &constants,
    double tolerance)
{
    const Patch *patch = candidate->getPatch();
    for ( long p = 0; p < normals.size(); p++ ) {
        bool beyond = true;
        for ( int i = 0; i < patch->getNumberOfVertices() && beyond; i++ ) {
            beyond = planeDistance(normals.get(p), constants.get(p), *patch->getVertices()[i]->point) > tolerance;
        }
        if ( beyond ) {
            return false;
        }
    }
    return true;
}

/**
The polygon cleaned for the clipper (see PlanarClipping::sanitizePolygon),
taking it; null when nothing is left
*/
Polygon2D *
DiscontinuityLocator::sanitized(Polygon2D *polygon) {
    if ( polygon == nullptr ) {
        return nullptr;
    }
    Polygon2D *clean = new Polygon2D();
    PlanarClipping::sanitizePolygon(*polygon, CLIPPER_MERGE_DISTANCE, MINIMUM_PIECE_WIDTH, clean);
    delete polygon;
    if ( !PlanarClipping::hasArea(*clean) ) {
        delete clean;
        return nullptr;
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
    WeilerAthertonPolygonClipper *clipper,
    bool *abandoned)
{
    if ( accumulated == nullptr ) {
        return added;
    }
    if ( added == nullptr ) {
        return accumulated;
    }
    Polygon2D *result = new Polygon2D();
    clipper->unionPolygons(accumulated, added, result);
    if ( clipper->isLastClipAbandoned() ) {
        *abandoned = true;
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
bool
DiscontinuityLocator::occluderPiece(
    const PatchMesh *receiver,
    const Vector3Dd &vertex,
    const PatchMesh *occluder,
    bool requireFacing,
    double tolerance,
    java::ArrayList<Vector2Dd> *piece)
{
    piece->clear();
    const Patch *patch = occluder->getPatch();
    if ( requireFacing && patch->getNormal().dotProduct(vertex) + patch->getPlaneConstant() <= tolerance ) {
        return false;
    }
    const PatchFrame &frame = receiver->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    const double vertexDistance = planeDistance(normal, constant, vertex);
    java::ArrayList<Vector3Dd> polygon;
    java::ArrayList<Vector3Dd> clipped;
    java::ArrayList<Vector3Dd> between;
    patchPolygon(occluder, &polygon);
    CentralProjection::clipByPlane(polygon, normal, constant, 0.0, &clipped);
    CentralProjection::clipByPlane(clipped, normal.multiply(-1.0), -constant + vertexDistance, tolerance, &between);
    if ( between.size() < 3 ) {
        return false;
    }
    java::ArrayList<Vector2Dd> projected;
    for ( long i = 0; i < between.size(); i++ ) {
        projected.add(frame.toPlane(CentralProjection::project(vertex, between.get(i), normal, constant)));
    }
    PlanarClipping::makeCounterClockwise(&projected);
    PlanarClipping::clipToConvex(projected, receiver->getOutline(), piece);
    return piece->size() >= 3;
}

/**
S_v: the union of the occluders projected from the source vertex onto the
receiver plane, clipped to the receiver, or null when it is empty. Its edges
are the VE events of the vertex
*/
Polygon2D *
DiscontinuityLocator::shadowFromVertex(
    const PatchMesh *receiver,
    const Vector3Dd &vertex,
    const java::ArrayList<const PatchMesh *> &occluders,
    WeilerAthertonPolygonClipper *clipper,
    double tolerance,
    bool *abandoned)
{
    Polygon2D *shadow = nullptr;
    java::ArrayList<Vector2Dd> onReceiver;
    for ( long o = 0; o < occluders.size(); o++ ) {
        if ( !occluderPiece(receiver, vertex, occluders.get(o), true, tolerance, &onReceiver)
          || isTooThin(onReceiver) ) {
            continue;
        }
        Polygon2D *piece = new Polygon2D();
        PlanarClipping::setPolygon(onReceiver, piece);
        shadow = unionInto(shadow, sanitized(piece), clipper, abandoned);
    }
    if ( shadow != nullptr && !PlanarClipping::hasArea(*shadow) ) {
        delete shadow;
        shadow = nullptr;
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
    const PatchMesh *receiver,
    const SourcePolygon *source,
    const java::ArrayList<const PatchMesh *> &occluders,
    WeilerAthertonPolygonClipper *clipper,
    double tolerance,
    bool *abandoned)
{
    const PatchFrame &frame = receiver->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    Polygon2D *bound = nullptr;
    java::ArrayList<Vector2Dd> piece;
    java::ArrayList<Vector2Dd> points;
    java::ArrayList<Vector2Dd> hull;
    java::ArrayList<Vector2Dd> onReceiver;
    for ( long o = 0; o < occluders.size() && !*abandoned; o++ ) {
        points.clear();
        for ( int i = 0; i < source->getNumberOfVertices(); i++ ) {
            const Vector3Dd &vertex = source->getVertex(i);
            if ( planeDistance(normal, constant, vertex) > tolerance
              && occluderPiece(receiver, vertex, occluders.get(o), false, tolerance, &piece) ) {
                for ( long k = 0; k < piece.size(); k++ ) {
                    points.add(piece.get(k));
                }
            }
        }
        PlanarClipping::convexHull(points, &hull);
        if ( hull.size() < 3 ) {
            continue;
        }
        PlanarClipping::clipToConvex(hull, receiver->getOutline(), &onReceiver);
        if ( onReceiver.size() >= 3 ) {
            Polygon2D *region = new Polygon2D();
            PlanarClipping::setPolygon(onReceiver, region);
            bound = unionInto(bound, sanitized(region), clipper, abandoned);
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
    java::ArrayList<DiscontinuitySegment> *segments)
{
    java::ArrayList<Vector2Dd> pieces;
    for ( long l = 0; l < polygon.loops.size(); l++ ) {
        const java::ArrayList<Vertex2D> &loop = polygon.loops.get(l)->vertices;
        const long n = loop.size();
        if ( n < 3 ) {
            continue;
        }
        for ( long i = 0; i < n; i++ ) {
            pieces.clear();
            PlanarClipping::clipSegmentToClosedPolygon(
                penumbra,
                Vector2Dd(loop.get(i).x, loop.get(i).y),
                Vector2Dd(loop.get((i + 1) % n).x, loop.get((i + 1) % n).y),
                tolerance,
                &pieces);
            for ( long k = 0; k + 1 < pieces.size(); k += 2 ) {
                segments->add(model.withEnds(pieces.get(k), pieces.get(k + 1)));
            }
        }
    }
}

/**
Rolls the segments of an abandoned pair back and leaves it unclassified
*/
void
DiscontinuityLocator::abandonPair(
    PatchMesh *receiver,
    const SourcePolygon *source,
    long firstSegment,
    DiscontinuityTable::UnclassifiedCause cause,
    java::ArrayList<DiscontinuitySegment> *segments)
{
    while ( segments->size() > firstSegment ) {
        segments->remove(segments->size() - 1);
    }
    receiver->getDiscontinuitiesForUpdate()->setUnclassified(source->getIndex(), cause);
}

void
DiscontinuityLocator::locateSource(
    PatchMesh *receiver,
    const SourcePolygon *source,
    const java::ArrayList<PatchMesh *> *meshes,
    const OccluderIndex *index,
    WeilerAthertonPolygonClipper *clipper,
    double tolerance,
    java::ArrayList<int> *candidates,
    java::ArrayList<int> *buffer,
    java::ArrayList<DiscontinuitySegment> *segments)
{
    const PatchFrame &frame = receiver->getFrame();
    const Vector3Dd &normal = frame.getNormal();
    const double constant = -normal.dotProduct(frame.getOrigin());
    const Patch *receiverPatch = receiver->getPatch();
    if ( receiver->getSourcePolygonIndex() == source->getIndex() ) {
        return;
    }

    // Facing each other
    bool sourceInFront = false;
    for ( int i = 0; i < source->getNumberOfVertices(); i++ ) {
        sourceInFront = sourceInFront || planeDistance(normal, constant, source->getVertex(i)) > tolerance;
    }
    bool receiverInFront = false;
    Vector3Dd boxMinimum = source->getMinimum();
    Vector3Dd boxMaximum = source->getMaximum();
    for ( int i = 0; i < receiverPatch->getNumberOfVertices(); i++ ) {
        const Vector3Dd &p = *receiverPatch->getVertices()[i]->point;
        receiverInFront = receiverInFront
            || planeDistance(source->getNormal(), source->getConstant(), p) > tolerance;
        boxMinimum = Vector3Dd(
            java::Math::min(boxMinimum.x(), p.x()), java::Math::min(boxMinimum.y(), p.y()),
            java::Math::min(boxMinimum.z(), p.z()));
        boxMaximum = Vector3Dd(
            java::Math::max(boxMaximum.x(), p.x()), java::Math::max(boxMaximum.y(), p.y()),
            java::Math::max(boxMaximum.z(), p.z()));
    }
    if ( !sourceInFront || !receiverInFront ) {
        return;
    }

    // The candidates are the patches whose box meets the box of the source
    // and the receiver (isOccluder rejects the others anyway), in patch order
    index->query(boxMinimum, boxMaximum, tolerance, candidates, buffer);
    java::ArrayList<Vector3Dd> shaftNormals;
    java::ArrayList<double> shaftConstants;
    shaftPlanes(receiver, source, tolerance, &shaftNormals, &shaftConstants);
    java::ArrayList<const PatchMesh *> occluders;
    for ( long c = 0; c < candidates->size(); c++ ) {
        const PatchMesh *candidate = meshes->get(candidates->get(c));
        if ( isOccluder(receiver, source, candidate, boxMinimum, boxMaximum, tolerance)
          && insideShaft(candidate, shaftNormals, shaftConstants, tolerance) ) {
            occluders.add(candidate);
        }
    }
    if ( occluders.size() == 0 ) {
        return;
    }
    // Budget: the clipping work grows with the occluders; beyond it the pair is left to the shadow rays
    const long firstSegment = segments->size();
    if ( occluders.size() > MAXIMUM_OCCLUDERS_PER_PAIR ) {
        abandonPair(receiver, source, firstSegment, DiscontinuityTable::TOO_MANY_OCCLUDERS, segments);
        return;
    }

    // S_v of every source vertex in front of the receiver
    bool abandoned = false;
    java::ArrayList<Polygon2D *> shadows; // Null where the vertex sees the whole receiver
    java::ArrayList<int> shadowVertices;
    for ( int i = 0; i < source->getNumberOfVertices() && !abandoned; i++ ) {
        if ( planeDistance(normal, constant, source->getVertex(i)) <= tolerance ) {
            continue;
        }
        Polygon2D *shadow = shadowFromVertex(receiver, source->getVertex(i), occluders, clipper, tolerance, &abandoned);
        shadows.add(shadow);
        shadowVertices.add(i);
    }

    // Umbra: hidden from every source vertex. Its boundary is made of edges of
    // the S_v, which are VE segments
    bool someVertexSeesAll = false;
    for ( long k = 0; k < shadows.size(); k++ ) {
        someVertexSeesAll = someVertexSeesAll || shadows.get(k) == nullptr;
    }
    Polygon2D *umbra = new Polygon2D();
    if ( !abandoned && !someVertexSeesAll && shadows.size() > 0 ) {
        PlanarClipping::copyPolygon(*shadows.get(0), umbra);
        for ( long k = 1; k < shadows.size() && PlanarClipping::hasArea(*umbra) && !abandoned; k++ ) {
            Polygon2D *inner = new Polygon2D();
            Polygon2D *outer = new Polygon2D();
            clipper->clipPolygons(shadows.get(k), umbra, inner, outer);
            abandoned = abandoned || clipper->isLastClipAbandoned();
            delete umbra;
            delete outer;
            umbra = sanitized(inner);
            if ( umbra == nullptr ) {
                umbra = new Polygon2D();
            }
        }
    }
    // The outer boundary of the penumbra, on the safe side
    Polygon2D *all = nullptr;
    if ( !abandoned ) {
        all = penumbraOuterBound(receiver, source, occluders, clipper, tolerance, &abandoned);
    }

    if ( abandoned ) {
        delete umbra;
        delete all;
        for ( long k = 0; k < shadows.size(); k++ ) {
            delete shadows.get(k);
        }
        receiver->getDiscontinuitiesForUpdate()->setUnclassified(
            source->getIndex(), DiscontinuityTable::CLIP_ABANDONED);
        return;
    }
    if ( all == nullptr ) {
        // The occluders cast no shadow on the receiver
        delete umbra;
        for ( long k = 0; k < shadows.size(); k++ ) {
            delete shadows.get(k);
        }
        return;
    }

    Polygon2D *penumbra = new Polygon2D();
    if ( PlanarClipping::hasArea(*umbra) ) {
        Polygon2D *inner = new Polygon2D();
        Polygon2D *outer = new Polygon2D();
        clipper->clipPolygons(umbra, all, inner, outer);
        abandoned = clipper->isLastClipAbandoned();
        delete inner;
        Polygon2D *clean = sanitized(outer);
        if ( clean != nullptr ) {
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
        receiver->getDiscontinuitiesForUpdate()->setUnclassified(
            source->getIndex(), DiscontinuityTable::CLIP_ABANDONED);
        return;
    }

    // VE events: the edges of every S_v in the closed penumbra
    for ( long k = 0; k < shadows.size(); k++ ) {
        if ( shadows.get(k) != nullptr ) {
            const DiscontinuitySegment model(Vector2Dd(), Vector2Dd(), DiscontinuitySegment::VE,
                source->getLevel(), source->getIndex(), shadowVertices.get(k));
            addEdgeSegments(*shadows.get(k), *penumbra, model, tolerance, segments);
        }
        delete shadows.get(k);
    }

    // EV events: the source projected through every occluder vertex between it and the receiver
    java::ArrayList<Vector2Dd> pieces;
    for ( long o = 0; o < occluders.size(); o++ ) {
        const Patch *patch = occluders.get(o)->getPatch();
        const DiscontinuitySegment model(Vector2Dd(), Vector2Dd(), DiscontinuitySegment::EV,
            source->getLevel(), source->getIndex(), occluders.get(o)->getIndex());
        for ( int j = 0; j < patch->getNumberOfVertices(); j++ ) {
            const Vector3Dd &w = *patch->getVertices()[j]->point;
            const double wDistance = planeDistance(normal, constant, w);
            if ( wDistance <= tolerance
              || planeDistance(source->getNormal(), source->getConstant(), w) <= tolerance ) {
                continue;
            }
            bool sourceBeyond = true;
            for ( int i = 0; i < source->getNumberOfVertices(); i++ ) {
                sourceBeyond = sourceBeyond
                    && planeDistance(normal, constant, source->getVertex(i)) > wDistance + tolerance;
            }
            if ( !sourceBeyond ) {
                continue;
            }
            for ( int i = 0; i < source->getNumberOfVertices(); i++ ) {
                Vector2Dd a = frame.toPlane(CentralProjection::project(source->getVertex(i), w, normal, constant));
                Vector2Dd b = frame.toPlane(
                    CentralProjection::project(source->getVertex(source->nextInLoop(i)), w, normal, constant));
                if ( !PlanarClipping::clipSegmentToConvex(receiver->getOutline(), &a, &b, 0.0) ) {
                    continue;
                }
                pieces.clear();
                PlanarClipping::clipSegmentToClosedPolygon(*penumbra, a, b, tolerance, &pieces);
                for ( long k = 0; k + 1 < pieces.size(); k += 2 ) {
                    segments->add(model.withEnds(pieces.get(k), pieces.get(k + 1)));
                }
            }
        }
        // Budget: the segments of the pair
        if ( segments->size() - firstSegment > MAXIMUM_EVENT_SEGMENTS_PER_PAIR ) {
            delete umbra;
            delete penumbra;
            abandonPair(receiver, source, firstSegment, DiscontinuityTable::TOO_MANY_SEGMENTS, segments);
            return;
        }
    }

    receiver->getDiscontinuitiesForUpdate()->setRegions(source->getIndex(), new ShadowRegions(umbra, penumbra));
}

/**
Drops the degenerate segments and the ones on the patch boundary, merges the
collinear overlapping ones (keeping the data of the first in canonical
order) and sorts them in canonical order
*/
void
DiscontinuityLocator::finish(
    const PatchMesh *receiver,
    double tolerance,
    java::ArrayList<DiscontinuitySegment> *segments)
{
    java::ArrayList<DiscontinuitySegment> kept;
    for ( long i = 0; i < segments->size(); i++ ) {
        const DiscontinuitySegment &s = segments->get(i);
        Vector2Dd a = s.getStart();
        Vector2Dd b = s.getEnd();
        if ( b.x < a.x || (b.x == a.x && b.y < a.y) ) {
            const Vector2Dd t = a;
            a = b;
            b = t;
        }
        if ( b.subtract(a).length() <= tolerance
          || PlanarClipping::liesOnConvexBoundary(receiver->getOutline(), a, b, tolerance) ) {
            continue;
        }
        kept.add(s.withEnds(a, b));
    }

    // Sweep in the order of the smaller x: a segment absorbs the later ones on its line that overlap it
    // (they start before its end), until none is left; the absorbed ones are marked, not removed
    sortSegments(&kept, true);
    java::ArrayList<bool> removed;
    for ( long i = 0; i < kept.size(); i++ ) {
        removed.add(false);
    }
    for ( long i = 0; i < kept.size(); i++ ) {
        if ( removed.get(i) ) {
            continue;
        }
        bool merged = true;
        while ( merged ) {
            merged = false;
            const Vector2Dd a = kept.get(i).getStart();
            const Vector2Dd d = kept.get(i).getEnd().subtract(a);
            const double length = d.length();
            const Vector2Dd u = d.multiply(1.0 / length);
            const double reach = kept.get(i).getEnd().x + tolerance;
            for ( long j = i + 1; j < kept.size() && kept.get(j).getStart().x <= reach; j++ ) {
                if ( removed.get(j) ) {
                    continue;
                }
                const Vector2Dd p = kept.get(j).getStart().subtract(a);
                const Vector2Dd q = kept.get(j).getEnd().subtract(a);
                if ( java::Math::abs(u.x * p.y - u.y * p.x) > tolerance
                  || java::Math::abs(u.x * q.y - u.y * q.x) > tolerance ) {
                    continue;
                }
                const double tp = u.x * p.x + u.y * p.y;
                const double tq = u.x * q.x + u.y * q.y;
                const double lo = java::Math::min(tp, tq);
                const double hi = java::Math::max(tp, tq);
                if ( lo > length + tolerance || hi < -tolerance ) {
                    continue;
                }
                const double startParameter = java::Math::min(0.0, lo);
                const double endParameter = java::Math::max(length, hi);
                const DiscontinuitySegment &first =
                    kept.get(i).compareTo(kept.get(j)) <= 0 ? kept.get(i) : kept.get(j);
                const DiscontinuitySegment joined =
                    first.withEnds(a.add(u.multiply(startParameter)), a.add(u.multiply(endParameter)));
                kept.set(i, joined);
                removed.set(j, true);
                merged = true;
                break;
            }
        }
    }
    java::ArrayList<DiscontinuitySegment> compact;
    for ( long i = 0; i < kept.size(); i++ ) {
        if ( !removed.get(i) ) {
            compact.add(kept.get(i));
        }
    }

    // Canonical order
    sortSegments(&compact, false);
    kept.clear();
    for ( long i = 0; i < compact.size(); i++ ) {
        kept.add(compact.get(i));
    }
    segments->clear();
    for ( long i = 0; i < kept.size(); i++ ) {
        segments->add(kept.get(i));
    }
}

bool
DiscontinuityLocator::precedes(const DiscontinuitySegment &a, const DiscontinuitySegment &b, bool byStartX) {
    if ( byStartX && a.getStart().x != b.getStart().x ) {
        return a.getStart().x < b.getStart().x;
    }
    return a.compareTo(b) < 0;
}

/**
Stable merge sort, by the x of the start then the canonical order, or by
the canonical order only
*/
void
DiscontinuityLocator::sortSegments(java::ArrayList<DiscontinuitySegment> *segments, bool byStartX) {
    const long n = segments->size();
    java::ArrayList<DiscontinuitySegment> buffer;
    for ( long i = 0; i < n; i++ ) {
        buffer.add(segments->get(i));
    }
    java::ArrayList<DiscontinuitySegment> *from = segments;
    java::ArrayList<DiscontinuitySegment> *to = &buffer;
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long low = 0; low < n; low += 2 * width ) {
            const long middle = low + width < n ? low + width : n;
            const long high = low + 2 * width < n ? low + 2 * width : n;
            long i = low;
            long j = middle;
            for ( long k = low; k < high; k++ ) {
                if ( i < middle && (j >= high || !precedes(from->get(j), from->get(i), byStartX)) ) {
                    to->set(k, from->get(i++));
                } else {
                    to->set(k, from->get(j++));
                }
            }
        }
        java::ArrayList<DiscontinuitySegment> *swap = from;
        from = to;
        to = swap;
    }
    if ( from != segments ) {
        for ( long i = 0; i < n; i++ ) {
            segments->set(i, from->get(i));
        }
    }
}

void
DiscontinuityLocator::locate(
    PatchMesh *receiver,
    const java::ArrayList<PatchMesh *> *meshes,
    const java::ArrayList<SourcePolygon *> *sources,
    const OccluderIndex *index,
    bool withEvents,
    WeilerAthertonPolygonClipper *clipper)
{
    const double tolerance = RELATIVE_TOLERANCE * receiver->getSize();
    java::ArrayList<DiscontinuitySegment> segments;
    java::ArrayList<int> candidates;
    java::ArrayList<int> buffer;
    addContactSegments(receiver, meshes, index, tolerance, &candidates, &buffer, &segments);
    if ( withEvents ) {
        for ( long s = 0; s < sources->size(); s++ ) {
            locateSource(receiver, sources->get(s), meshes, index, clipper, tolerance, &candidates, &buffer,
                &segments);
        }
    }
    finish(receiver, tolerance, &segments);
    receiver->getDiscontinuitiesForUpdate()->setSegments(segments);
}
