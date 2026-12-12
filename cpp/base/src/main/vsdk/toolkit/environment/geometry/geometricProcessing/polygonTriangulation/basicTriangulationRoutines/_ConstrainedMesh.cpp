#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_InteriorConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"

void insertBoundary(const java::ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh)
{
    for (long edge = 0; edge < boundary.size(); ++edge) {
        const Vector2Dd& a = boundary.get(edge).start;
        const Vector2Dd& b = boundary.get(edge).end;
        int pieces = 1;
        if (edgeLength > 0.0) {
            const double length = java::Math::sqrt(_PlanarConstructions::squaredDistance(a, b));
            pieces = java::Math::max(1, static_cast<int>(java::Math::round(length / edgeLength)));
        }
        _ConstrainedMesh::VertexHandle previous = mesh.insert(a);
        for (int i = 1; i <= pieces; ++i) {
            const double t = static_cast<double>(i) / pieces;
            const Vector2Dd point = i == pieces ? b :
                Vector2Dd(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y));
            const _ConstrainedMesh::VertexHandle current = mesh.insert(point);
            if (current != previous) {
                mesh.insertConstraint(previous, current);
            }
            previous = current;
        }
    }
}

void insertInteriorConstraints(const _InteriorConstraints& interior, double edgeLength, _ConstrainedMesh& mesh)
{
    insertBoundary(interior.getEdges(), edgeLength, mesh);
    for (long i = 0; i < interior.getPoints().size(); ++i) {
        mesh.insert(interior.getPoints().get(i));
    }
}

// Even-odd rule, with the crossings of a horizontal ray to the right of the point.
static bool isInside(const java::ArrayList<_BoundaryEdge>& boundary, const Vector2Dd& point)
{
    bool inside = false;
    for (long i = 0; i < boundary.size(); ++i) {
        const Vector2Dd& a = boundary.get(i).start;
        const Vector2Dd& b = boundary.get(i).end;
        if ((a.y > point.y) != (b.y > point.y)) {
            const int side = _PlanarPredicates::orientation(a, b, point);
            if ((b.y > a.y && side > 0) || (b.y < a.y && side < 0)) {
                inside = !inside;
            }
        }
    }
    return inside;
}

static void markRegionsInDomain(const java::ArrayList<_BoundaryEdge>& boundary, _ConstrainedMesh& mesh)
{
    for (const _ConstrainedMesh::FaceHandle face : mesh.allFaceHandles()) {
        face->setInDomain(false);
    }
    _HandleMap<_ConstrainedMesh::FaceHandle, bool> visited(false);
    for (const _ConstrainedMesh::FaceHandle start : mesh.finiteFaceHandles()) {
        if (visited.get(start)) {
            continue;
        }
        visited.get(start) = true;
        java::ArrayList<_ConstrainedMesh::FaceHandle> region;
        java::ArrayList<_ConstrainedMesh::FaceHandle> pending;
        pending.add(start);
        bool isUnbounded = false;
        _ConstrainedMesh::FaceHandle largest = start;
        while (!pending.isEmpty()) {
            const _ConstrainedMesh::FaceHandle face = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            region.add(face);
            if (signedArea(mesh, face) > signedArea(mesh, largest)) {
                largest = face;
            }
            for (int i = 0; i < 3; ++i) {
                const _ConstrainedMesh::FaceHandle neighbor = face->neighbor(i);
                if (face->isConstrained(i)) {
                    continue;
                }
                if (mesh.isInfinite(neighbor)) {
                    isUnbounded = true;
                }
                else if (!visited.get(neighbor)) {
                    visited.get(neighbor) = true;
                    pending.add(neighbor);
                }
            }
        }
        if (isUnbounded || !isInside(boundary, _PlanarConstructions::centroid(largest->vertex(0)->point(),
                largest->vertex(1)->point(), largest->vertex(2)->point()))) {
            continue;
        }
        for (long i = 0; i < region.size(); ++i) {
            region.get(i)->setInDomain(true);
        }
    }
}

void markDomain(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
    _ConstrainedMesh& mesh)
{
    if (interior.isEmpty()) {
        markDomainInTriangulation(mesh);
    }
    else {
        markRegionsInDomain(boundary, mesh);
    }
}

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle face)
{
    const _PlanarTriangle triangle = mesh.triangle(face);
    return _PlanarConstructions::signedArea(
        triangle.corners[0], triangle.corners[1], triangle.corners[2]);
}

double interiorArea(const _ConstrainedMesh& mesh)
{
    double area = 0.0;
    for (const _ConstrainedMesh::FaceHandle face : mesh.finiteFaceHandles()) {
        if (face->isInDomain()) {
            area += signedArea(mesh, face);
        }
    }
    return area;
}
