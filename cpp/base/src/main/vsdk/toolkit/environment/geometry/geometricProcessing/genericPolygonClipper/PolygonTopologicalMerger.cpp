#include <cmath>
#include <cstddef>
#include <cstdint>

#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/PolygonTopologicalMerger.h"
static Vertex2D copyVertex(const Vertex2D& v)
{
    return Vertex2D(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
}

static bool samePoint(const Vertex2D& a, const Vertex2D& b, double epsilon)
{
    return std::fabs(a.x - b.x) <= epsilon && std::fabs(a.y - b.y) <= epsilon;
}

static bool areCollinear(const Vertex2D& a, const Vertex2D& b, const Vertex2D& c, double epsilon)
{
    double abx = b.x - a.x;
    double aby = b.y - a.y;
    double bcx = c.x - b.x;
    double bcy = c.y - b.y;
    double cross = abx * bcy - aby * bcx;
    return std::fabs(cross) <= epsilon;
}

static java::ArrayList<Vertex2D> normalizeContour(_Polygon2DContour* contour, double epsilon)
{
    java::ArrayList<Vertex2D> withoutDuplicates;
    java::ArrayList<Vertex2D> simplified;
    for (long int i = 0; i < contour->vertices.size(); ++i) {
        Vertex2D v = contour->vertices.get(i);
        if (withoutDuplicates.size() == 0 ||
            !samePoint(withoutDuplicates.get(withoutDuplicates.size() - 1), v, epsilon)) {
            withoutDuplicates.add(copyVertex(v));
        }
    }
    if (withoutDuplicates.size() > 1 &&
        samePoint(withoutDuplicates.get(0), withoutDuplicates.get(withoutDuplicates.size() - 1), epsilon)) {
        withoutDuplicates.remove(withoutDuplicates.size() - 1);
    }
    for (size_t i = 0; i < static_cast<size_t>(withoutDuplicates.size()); ++i) {
        const Vertex2D& prev = withoutDuplicates.get((i + withoutDuplicates.size() - 1) % withoutDuplicates.size());
        const Vertex2D& cur = withoutDuplicates.get(i);
        const Vertex2D& next = withoutDuplicates.get((i + 1) % withoutDuplicates.size());
        if (withoutDuplicates.size() >= 3 && areCollinear(prev, cur, next, epsilon)) {
            continue;
        }
        simplified.add(copyVertex(cur));
    }
    return simplified;
}

static bool areEquivalentContours(const java::ArrayList<Vertex2D>& a, const java::ArrayList<Vertex2D>& b, double epsilon)
{
    if (a.size() != b.size()) return false;
    int n = static_cast<int>(a.size());
    if (n == 0) return true;
    for (int start = 0; start < n; ++start) {
        if (!samePoint(a.get(0), b.get(start), epsilon)) continue;
        bool forward = true;
        for (int i = 0; i < n; ++i) {
            if (!samePoint(a.get(i), b.get((start + i) % n), epsilon)) {
                forward = false;
                break;
            }
        }
        if (forward) return true;
    }
    return false;
}

struct PointKey {
    long long quantizedX;
    long long quantizedY;
    explicit PointKey(const Vertex2D& p, double epsilon)
        : quantizedX(static_cast<long long>(std::llround(p.x / epsilon))),
          quantizedY(static_cast<long long>(std::llround(p.y / epsilon))) {}
    bool operator==(const PointKey& o) const { return quantizedX == o.quantizedX && quantizedY == o.quantizedY; }
};

static int compareKeys(const PointKey& a, const PointKey& b)
{
    if (a.quantizedX < b.quantizedX) return -1;
    if (a.quantizedX > b.quantizedX) return 1;
    if (a.quantizedY < b.quantizedY) return -1;
    if (a.quantizedY > b.quantizedY) return 1;
    return 0;
}

static bool containsIndex(const java::ArrayList<int>& values, int value)
{
    for (long int i = 0; i < values.size(); ++i) {
        if (values.get(i) == value) {
            return true;
        }
    }
    return false;
}

static void addOutgoingIndex(
    java::HashMap<PointKey, java::ArrayList<int> >& outgoing,
    const PointKey& key, int index)
{
    java::ArrayList<int>* values = outgoing.get(key);
    if (values == 0) {
        java::ArrayList<int> newValues;
        newValues.add(index);
        outgoing.put(key, newValues);
        return;
    }
    values->add(index);
}

/**
Cells of the ends of an edge, the same for both directions. It only has the
cells and not the points: a hash map uses all the bytes of its keys, and the
same point can come with different rounding errors.
*/
struct EdgeKey {
    PointKey startKey;
    PointKey endKey;
    EdgeKey(const PointKey& a, const PointKey& b)
        : startKey(compareKeys(a, b) <= 0 ? a : b), endKey(compareKeys(a, b) <= 0 ? b : a) {}
    bool operator==(const EdgeKey& o) const { return startKey == o.startKey && endKey == o.endKey; }
};

struct Segment2D {
    Vertex2D start;
    Vertex2D end;
    // Only used by ArrayList
    Segment2D() : start(), end() {}
    Segment2D(const Vertex2D& startIn, const Vertex2D& endIn) : start(startIn), end(endIn) {}
};

struct SplitPoint {
    double segmentParameter;
    Vertex2D point;
    // Only used by ArrayList
    SplitPoint() : segmentParameter(0.0), point() {}
    SplitPoint(double segmentParameterIn, const Vertex2D& pointIn) : segmentParameter(segmentParameterIn), point(pointIn) {}
    bool operator<(const SplitPoint& o) const { return segmentParameter < o.segmentParameter; }
};

static void sortSplitPoints(java::ArrayList<SplitPoint>& values)
{
    for (size_t i = 1; i < static_cast<size_t>(values.size()); ++i) {
        SplitPoint key = values.get(i);
        size_t j = i;
        while (j > 0 && key < values.get(j - 1)) {
            values.get(j) = values.get(j - 1);
            --j;
        }
        values.get(j) = key;
    }
}

struct DirectedEdge {
    Vertex2D start;
    Vertex2D end;
    // Only used by ArrayList
    DirectedEdge() : start(), end() {}
    DirectedEdge(const Vertex2D& s, const Vertex2D& e) : start(s), end(e) {}
};

static double parameterOnSegment(const Segment2D& seg, const Vertex2D& p, double epsilon)
{
    double dx = seg.end.x - seg.start.x;
    double dy = seg.end.y - seg.start.y;
    double len2 = dx * dx + dy * dy;
    if (len2 <= epsilon * epsilon) return -1.0;
    double t = ((p.x - seg.start.x) * dx + (p.y - seg.start.y) * dy) / len2;
    if (t < -epsilon || t > 1.0 + epsilon) return -1.0;
    if (t < 0.0) t = 0.0;
    else if (t > 1.0) t = 1.0;
    double projx = seg.start.x + t * dx;
    double projy = seg.start.y + t * dy;
    double dist2 = (p.x - projx) * (p.x - projx) + (p.y - projy) * (p.y - projy);
    if (dist2 > epsilon * epsilon) return -1.0;
    return t;
}

static void maybeAddPointOnSegment(const Segment2D& seg, const Vertex2D& p, double epsilon, java::ArrayList<SplitPoint>& out)
{
    double t = parameterOnSegment(seg, p, epsilon);
    if (t < -0.5) return;
    out.add(SplitPoint(t, copyVertex(p)));
}

static java::ArrayList<SplitPoint> dedupSplitPoints(const java::ArrayList<SplitPoint>& in, double epsilon)
{
    java::ArrayList<SplitPoint> out;
    for (size_t i = 0; i < static_cast<size_t>(in.size()); ++i) {
        const SplitPoint& cur = in.get(i);
        if (out.size() == 0
            || std::fabs(out.get(out.size() - 1).segmentParameter - cur.segmentParameter) > epsilon
            || !samePoint(out.get(out.size() - 1).point, cur.point, epsilon)) {
            out.add(cur);
        }
    }
    return out;
}

struct MergerVertexIndex {
    double x;
    double y;
    long order;
};

static void sortMergerVertices(MergerVertexIndex* values, MergerVertexIndex* scratch, long begin, long end)
{
    if (end - begin < 2) return;
    const long middle = begin + (end - begin) / 2;
    sortMergerVertices(values, scratch, begin, middle);
    sortMergerVertices(values, scratch, middle, end);
    long a = begin, b = middle;
    for (long i = begin; i < end; ++i) {
        if (b == end || (a < middle && values[a].x <= values[b].x)) scratch[i] = values[a++];
        else scratch[i] = values[b++];
    }
    for (long i = begin; i < end; ++i) values[i] = scratch[i];
}

static void sortMergerOrders(long* values, long* scratch, long begin, long end)
{
    if (end - begin < 2) return;
    const long middle = begin + (end - begin) / 2;
    sortMergerOrders(values, scratch, begin, middle);
    sortMergerOrders(values, scratch, middle, end);
    long a = begin, b = middle;
    for (long i = begin; i < end; ++i) {
        if (b == end || (a < middle && values[a] <= values[b])) scratch[i] = values[a++];
        else scratch[i] = values[b++];
    }
    for (long i = begin; i < end; ++i) values[i] = scratch[i];
}

/**
Gives the pieces of the segments, without repeated ones, and for each one the
times it is used in its direction minus the times in the opposite one.
*/
static void splitAndAccumulateSegments(
    const java::ArrayList<Segment2D>& segments, double epsilon,
    java::ArrayList<DirectedEdge>& edges, java::ArrayList<int>& balances)
{
    java::HashMap<EdgeKey, int> positions;
    const long vertexCount = 2 * segments.size();
    MergerVertexIndex* vertices = new MergerVertexIndex[vertexCount];
    MergerVertexIndex* scratch = new MergerVertexIndex[vertexCount];
    long* candidates = new long[vertexCount];
    long* candidateScratch = new long[vertexCount];
    for (long i = 0; i < vertexCount; ++i) {
        const Vertex2D& p = i % 2 == 0 ? segments.get(i / 2).start : segments.get(i / 2).end;
        vertices[i].x = p.x;
        vertices[i].y = p.y;
        vertices[i].order = i;
    }
    sortMergerVertices(vertices, scratch, 0, vertexCount);
    for (size_t i = 0; i < static_cast<size_t>(segments.size()); ++i) {
        const Segment2D& seg = segments.get(i);
        java::ArrayList<SplitPoint> splitPoints;
        splitPoints.add(SplitPoint(0.0, seg.start));
        splitPoints.add(SplitPoint(1.0, seg.end));
        const double minX = (seg.start.x < seg.end.x ? seg.start.x : seg.end.x) - epsilon;
        const double maxX = (seg.start.x > seg.end.x ? seg.start.x : seg.end.x) + epsilon;
        const double minY = (seg.start.y < seg.end.y ? seg.start.y : seg.end.y) - epsilon;
        const double maxY = (seg.start.y > seg.end.y ? seg.start.y : seg.end.y) + epsilon;
        long low = 0, high = vertexCount;
        while (low < high) {
            const long middle = low + (high - low) / 2;
            if (vertices[middle].x < minX) low = middle + 1;
            else high = middle;
        }
        long candidateCount = 0;
        for (long j = low; j < vertexCount && vertices[j].x <= maxX; ++j) {
            if (vertices[j].y >= minY && vertices[j].y <= maxY) candidates[candidateCount++] = vertices[j].order;
        }
        // Keep the original order for equal split parameters and coordinates.
        sortMergerOrders(candidates, candidateScratch, 0, candidateCount);
        for (long j = 0; j < candidateCount; ++j) {
            const long order = candidates[j];
            const Segment2D& source = segments.get(order / 2);
            maybeAddPointOnSegment(seg, order % 2 == 0 ? source.start : source.end, epsilon, splitPoints);
        }
        sortSplitPoints(splitPoints);
        java::ArrayList<SplitPoint> dedup = dedupSplitPoints(splitPoints, epsilon);
        for (size_t j = 0; j + 1 < static_cast<size_t>(dedup.size()); ++j) {
            const Vertex2D& p0 = dedup.get(j).point;
            const Vertex2D& p1 = dedup.get(j + 1).point;
            if (samePoint(p0, p1, epsilon)) continue;
            const PointKey key0(p0, epsilon);
            const PointKey key1(p1, epsilon);
            const EdgeKey key(key0, key1);
            const int *position = positions.get(key);
            if (position == 0) {
                positions.put(key, (int)edges.size());
                edges.add(DirectedEdge(p0, p1));
                balances.add(1);
            }
            else if (samePoint(edges.get(*position).start, p0, epsilon)) {
                balances.get(*position) += 1;
            }
            else {
                balances.get(*position) -= 1;
            }
        }
    }
    delete[] candidateScratch;
    delete[] candidates;
    delete[] scratch;
    delete[] vertices;
}

static int chooseNextEdge(
    const java::ArrayList<DirectedEdge>& edges, const java::ArrayList<int>& candidates,
    const java::ArrayList<int>& used, double prevDx, double prevDy)
{
    int selected = -1;
    double bestAngle = 1e308;
    for (size_t i = 0; i < static_cast<size_t>(candidates.size()); ++i) {
        int idx = candidates.get(i);
        if (containsIndex(used, idx)) continue;
        const DirectedEdge& e = edges.get(idx);
        double dx = e.end.x - e.start.x;
        double dy = e.end.y - e.start.y;
        double cross = prevDx * dy - prevDy * dx;
        double dot = prevDx * dx + prevDy * dy;
        double angle = std::atan2(cross, dot);
        if (angle <= 0.0) angle += 2.0 * M_PI;
        if (angle < bestAngle) {
            bestAngle = angle;
            selected = idx;
        }
    }
    return selected;
}

static java::ArrayList<Vertex2D> traceLoop(
    const java::ArrayList<DirectedEdge>& edges, int startEdgeIndex,
    const java::HashMap<PointKey, java::ArrayList<int> >& outgoing,
    java::ArrayList<int>& used, double epsilon)
{
    java::ArrayList<Vertex2D> loop;
    const DirectedEdge& startEdge = edges.get(startEdgeIndex);
    Vertex2D start = startEdge.start;
    Vertex2D current = startEdge.end;
    double prevDx = startEdge.end.x - startEdge.start.x;
    double prevDy = startEdge.end.y - startEdge.start.y;
    int guard = static_cast<int>(edges.size()) * 2 + 4;

    used.add(startEdgeIndex);
    loop.add(copyVertex(start));
    loop.add(copyVertex(current));

    while (!samePoint(current, start, epsilon) && guard > 0) {
        PointKey key(current, epsilon);
        int nextEdge = -1;
        const java::ArrayList<int>* candidates = outgoing.get(key);
        if (candidates != 0) {
            nextEdge = chooseNextEdge(edges, *candidates, used, prevDx, prevDy);
        }
        if (nextEdge < 0) break;
        used.add(nextEdge);
        const DirectedEdge& e = edges.get(nextEdge);
        prevDx = e.end.x - e.start.x;
        prevDy = e.end.y - e.start.y;
        current = e.end;
        if (!samePoint(current, start, epsilon)) {
            loop.add(copyVertex(current));
        }
        guard--;
    }
    if (loop.size() > 1 && samePoint(loop.get(0), loop.get(loop.size() - 1), epsilon)) {
        loop.remove(loop.size() - 1);
    }
    return loop;
}

static java::ArrayList< java::ArrayList<Vertex2D> > extractLoopsFromBoundaryEdges(
    const java::ArrayList<DirectedEdge>& edges, double epsilon)
{
    java::HashMap<PointKey, java::ArrayList<int> > outgoing;
    java::ArrayList<int> used;
    java::ArrayList< java::ArrayList<Vertex2D> > loops;
    for (size_t i = 0; i < static_cast<size_t>(edges.size()); ++i) {
        PointKey key(edges.get(i).start, epsilon);
        addOutgoingIndex(outgoing, key, static_cast<int>(i));
    }
    for (size_t i = 0; i < static_cast<size_t>(edges.size()); ++i) {
        if (containsIndex(used, static_cast<int>(i))) continue;
        java::ArrayList<Vertex2D> loop = traceLoop(edges, static_cast<int>(i), outgoing, used, epsilon);
        if (loop.size() >= 3) loops.add(loop);
    }
    return loops;
}

static java::ArrayList< java::ArrayList<Vertex2D> > weldInternalEdges(
    const java::ArrayList< java::ArrayList<Vertex2D> >& contours, double epsilon)
{
    java::ArrayList<Segment2D> segments;
    for (size_t i = 0; i < static_cast<size_t>(contours.size()); ++i) {
        const java::ArrayList<Vertex2D>& contour = contours.get(i);
        for (size_t j = 0; j < static_cast<size_t>(contour.size()); ++j) {
            const Vertex2D& a = contour.get(j);
            const Vertex2D& b = contour.get((j + 1) % contour.size());
            if (samePoint(a, b, epsilon)) continue;
            segments.add(Segment2D(copyVertex(a), copyVertex(b)));
        }
    }
    if (segments.size() == 0) return contours;

    java::ArrayList<DirectedEdge> edges;
    java::ArrayList<int> balances;
    splitAndAccumulateSegments(segments, epsilon, edges, balances);

    java::ArrayList<DirectedEdge> boundaryEdges;
    for (long int i = 0; i < edges.size(); ++i) {
        const DirectedEdge& edge = edges.get(i);
        if (balances.get(i) > 0) boundaryEdges.add(edge);
        else if (balances.get(i) < 0) boundaryEdges.add(DirectedEdge(edge.end, edge.start));
    }
    if (boundaryEdges.size() == 0) return java::ArrayList< java::ArrayList<Vertex2D> >();
    return extractLoopsFromBoundaryEdges(boundaryEdges, epsilon);
}

void PolygonTopologicalMerger::mergeInPlace(Polygon2D* polygon) { mergeInPlace(polygon, 1E-9); }

void PolygonTopologicalMerger::mergeInPlace(Polygon2D* polygon, double epsilon)
{
    if (polygon == 0) return;
    java::ArrayList< java::ArrayList<Vertex2D> > canonicalContours;
    java::HashMap<long long, java::ArrayList<int> > contourBins;
    java::ArrayList<int> unindexedContours;

    for (long int i = 0; i < polygon->loops.size(); ++i) {
        _Polygon2DContour* contour = polygon->loops.get(i);
        java::ArrayList<Vertex2D> normalized = normalizeContour(contour, epsilon);
        if (normalized.size() < 3) continue;

        double minX = normalized.get(0).x;
        for (long j = 1; j < normalized.size(); ++j) {
            if (normalized.get(j).x < minX) minX = normalized.get(j).x;
        }
        const double cell = epsilon > 0 ? minX / epsilon : 0;
        // Outside this range floating-point bin numbers can no longer resolve
        // adjacent cells reliably. Compare those contours without an index.
        const bool indexed = epsilon > 0 && cell > -1.0e15 && cell < 1.0e15;
        const long long bin = indexed ? static_cast<long long>(std::floor(cell)) : 0;
        bool duplicate = false;
        if (indexed) {
            for (int offset = -2; offset <= 2 && !duplicate; ++offset) {
                const java::ArrayList<int>* indices = contourBins.get(bin + offset);
                if (!indices) continue;
                for (long j = 0; j < indices->size(); ++j) {
                    if (areEquivalentContours(canonicalContours.get(indices->get(j)), normalized, epsilon)) {
                        duplicate = true;
                        break;
                    }
                }
            }
            for (long j = 0; j < unindexedContours.size() && !duplicate; ++j) {
                duplicate = areEquivalentContours(canonicalContours.get(unindexedContours.get(j)), normalized, epsilon);
            }
        }
        else {
            for (long j = 0; j < canonicalContours.size() && !duplicate; ++j) {
                duplicate = areEquivalentContours(canonicalContours.get(j), normalized, epsilon);
            }
        }
        if (!duplicate) {
            const int index = static_cast<int>(canonicalContours.size());
            canonicalContours.add(normalized);
            if (indexed) {
                java::ArrayList<int>* indices = contourBins.get(bin);
                if (indices) indices->add(index);
                else {
                    java::ArrayList<int> values;
                    values.add(index);
                    contourBins.put(bin, values);
                }
            }
            else unindexedContours.add(index);
        }
    }

    canonicalContours = weldInternalEdges(canonicalContours, epsilon);

    for (long int i = 0; i < polygon->loops.size(); ++i) {
        delete polygon->loops.get(i);
    }
    polygon->loops.clear();

    for (size_t i = 0; i < static_cast<size_t>(canonicalContours.size()); ++i) {
        polygon->nextLoop();
        const java::ArrayList<Vertex2D>& contour = canonicalContours.get(i);
        for (size_t j = 0; j < static_cast<size_t>(contour.size()); ++j) {
            const Vertex2D& v = contour.get(j);
            polygon->addVertex(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
        }
    }

    if (polygon->loops.size() == 0) polygon->nextLoop();
}
