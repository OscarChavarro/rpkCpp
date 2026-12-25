#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_InteriorConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"

void insertBoundary(const ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh)
{
    for (long edge = 0; edge < boundary.size(); ++edge) {
        const Vector2Dd& a = boundary.get(edge).getStart();
        const Vector2Dd& b = boundary.get(edge).getEnd();
        int pieces = 1;
        if (edgeLength > 0.0) {
            const double length = Math::sqrt(_PlanarConstructions::squaredDistance(a, b));
            pieces = Math::max(1, (int)Math::round(length / edgeLength));
        }
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        _ConstrainedMesh::VertexHandle previousRef = mesh.insert(a);
        for (int i = 1; i <= pieces; ++i) {
            const double t = (double)i / pieces;
            Vector2Dd point(a.x() + t * (b.x() - a.x()), a.y() + t * (b.y() - a.y()));
            if (i == pieces) {
                point = b;
            }
            /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            const _ConstrainedMesh::VertexHandle currentRef = mesh.insert(point);
            if (currentRef != previousRef) {
                mesh.insertConstraint(previousRef, currentRef);
            }
            previousRef = currentRef;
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
static BOOLEAN isInside(const ArrayList<_BoundaryEdge>& boundary, const Vector2Dd& point)
{
    BOOLEAN inside = FALSE;
    for (long i = 0; i < boundary.size(); ++i) {
        const Vector2Dd& a = boundary.get(i).getStart();
        const Vector2Dd& b = boundary.get(i).getEnd();
        if ((a.y() > point.y()) != (b.y() > point.y())) {
            const int side = _PlanarPredicates::orientation(a, b, point);
            if ((b.y() > a.y() && side > 0) || (b.y() < a.y() && side < 0)) {
                inside = !inside;
            }
        }
    }
    return inside;
}

static void markRegionsInDomain(const ArrayList<_BoundaryEdge>& boundary, _ConstrainedMesh& mesh)
{
    const _Triangulation2::AllFaceHandles allFaces = mesh.allFaceHandles();
    const _Triangulation2::AllFaceHandleIterator allEnd = allFaces.end();
    for (_Triangulation2::AllFaceHandleIterator all = allFaces.begin(); all != allEnd; ++all) {
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        _ConstrainedMesh::FaceHandle const faceRef = *all;
        faceRef->setInDomain(FALSE);
    }
    _HandleMap<_DelaunayMeshFaceBase2*, BOOLEAN> visited(FALSE);
    const _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    const _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        _ConstrainedMesh::FaceHandle const startRef = *it;
        if (visited.get(startRef)) {
            continue;
        }
        visited.get(startRef) = TRUE;
        ArrayList<_DelaunayMeshFaceBase2*> region;
        ArrayList<_DelaunayMeshFaceBase2*> pending;
        pending.add(startRef);
        BOOLEAN isUnbounded = FALSE;
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        _ConstrainedMesh::FaceHandle largestRef = startRef;
        while (!pending.isEmpty()) {
            /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            _ConstrainedMesh::FaceHandle const faceRef = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            region.add(faceRef);
            if (signedArea(mesh, faceRef) > signedArea(mesh, largestRef)) {
                largestRef = faceRef;
            }
            for (int i = 0; i < 3; ++i) {
                /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
                /// erased.
                _ConstrainedMesh::FaceHandle const neighborRef = faceRef->neighbor(i);
                if (faceRef->isConstrained(i)) {
                    continue;
                }
                if (mesh.isInfinite(neighborRef)) {
                    isUnbounded = TRUE;
                }
                else if (!visited.get(neighborRef)) {
                    visited.get(neighborRef) = TRUE;
                    pending.add(neighborRef);
                }
            }
        }
        if (isUnbounded || !isInside(boundary, _PlanarConstructions::centroid(largestRef->vertex(0)->point(),
                largestRef->vertex(1)->point(), largestRef->vertex(2)->point()))) {
            continue;
        }
        for (long i = 0; i < region.size(); ++i) {
            region.get(i)->setInDomain(TRUE);
        }
    }
}

void markDomain(const ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
    _ConstrainedMesh& mesh)
{
    if (interior.isEmpty()) {
        markDomainInTriangulation(mesh);
    }
    else {
        markRegionsInDomain(boundary, mesh);
    }
}

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle faceRef)
{
    const _PlanarTriangle triangle = mesh.triangle(faceRef);
    return _PlanarConstructions::signedArea(
        triangle.getCorners()[0], triangle.getCorners()[1], triangle.getCorners()[2]);
}

double interiorArea(const _ConstrainedMesh& mesh)
{
    double area = 0.0;
    _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        const _ConstrainedMesh::FaceHandle faceRef = *it;
        if (faceRef->isInDomain()) {
            area += signedArea(mesh, faceRef);
        }
    }
    return area;
}
