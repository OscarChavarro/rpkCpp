#include "OptimizedTriangulator.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydMethod.h"

// One point inside each region enclosed by the boundary.
static java::ArrayList<Vector2Dd> findInteriorSeeds(const _ConstrainedMesh& mesh)
{
    java::ArrayList<Vector2Dd> seeds;
    _HandleMap<_ConstrainedMesh::FaceHandle, bool> visited(false);
    for (const _ConstrainedMesh::FaceHandle start : mesh.finiteFaceHandles()) {
        if (!start->isInDomain() || visited.get(start)) {
            continue;
        }
        visited.get(start) = true;
        _ConstrainedMesh::FaceHandle largest = start;
        java::ArrayList<_ConstrainedMesh::FaceHandle> pending;
        pending.add(start);
        while (!pending.isEmpty()) {
            const _ConstrainedMesh::FaceHandle face = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            if (signedArea(mesh, face) > signedArea(mesh, largest)) {
                largest = face;
            }
            for (int i = 0; i < 3; ++i) {
                const _ConstrainedMesh::FaceHandle neighbor = face->neighbor(i);
                if (!face->isConstrained(i) && !visited.get(neighbor)) {
                    visited.get(neighbor) = true;
                    pending.add(neighbor);
                }
            }
        }
        seeds.add(_PlanarConstructions::centroid(largest->vertex(0)->point(),
            largest->vertex(1)->point(), largest->vertex(2)->point()));
    }
    return seeds;
}

OptimizedTriangulator::OptimizedTriangulator(double edgeLength, int targetTriangleCount, int lloydIterations)
    : RefinedTriangulator(edgeLength, targetTriangleCount)
    , lloydIterations(lloydIterations)
{
}

void OptimizedTriangulator::buildMesh(const java::ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    RefinedTriangulator::buildMesh(boundary, interior, mesh);
    if (lloydIterations > 0) {
        optimizeWithLloydMethod(mesh, lloydIterations, findInteriorSeeds(mesh), interior.getPoints());
        markDomain(boundary, interior, mesh);
    }
}
