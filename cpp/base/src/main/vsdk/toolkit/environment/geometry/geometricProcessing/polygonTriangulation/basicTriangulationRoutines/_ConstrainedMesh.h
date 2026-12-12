#ifndef CONSTRAINED_MESH_H
#define CONSTRAINED_MESH_H

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.h"

// Triangulation shared by all the algorithms, and the operations on it that do
// not belong to any of them.

typedef _TriangulationDataStructure2<
    _DelaunayMeshVertexBase2<>,
    _DelaunayMeshFaceBase2<>> _ConstrainedMeshDataStructure;
typedef _ConstrainedDelaunayTriangulation2<_ConstrainedMeshDataStructure> _ConstrainedMesh;

class _BoundaryEdge {
public:
    Vector2Dd start;
    Vector2Dd end;
};

class _InteriorConstraints;

// Splits long boundary edges into equal pieces close to the desired length.
// Edges are not split when the length is zero.
void insertBoundary(const java::ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh);

// Inserts the edges as constraints, divided as `insertBoundary` does, and the points as vertices.
void insertInteriorConstraints(const _InteriorConstraints& interior, double edgeLength, _ConstrainedMesh& mesh);

// Marks the faces of the region enclosed by the boundary as being in the domain. Without interior
// constraints every constrained edge is on the boundary, and the even-odd rule decides. With them,
// the faces are grouped in regions separated by constrained edges, and a point of each region is
// tested against the boundary.
void markDomain(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
    _ConstrainedMesh& mesh);

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle face);
double interiorArea(const _ConstrainedMesh& mesh);

#endif
