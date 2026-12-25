#ifndef CONSTRAINED_MESH_H
#define CONSTRAINED_MESH_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h"

// Triangulation shared by all the algorithms, and the operations on it that do
// not belong to any of them.

class _ConstrainedMesh : public _ConstrainedDelaunayTriangulation2 {
public:
    _ConstrainedMesh() {}
    virtual ~_ConstrainedMesh() {}
};

class _BoundaryEdge {
private:
    Vector2Dd start;
    Vector2Dd end;

public:
    // Only used by ArrayList
    _BoundaryEdge() {}
    _BoundaryEdge(const Vector2Dd& startPoint, const Vector2Dd& endPoint)
        : start(startPoint), end(endPoint) {}

    BOOLEAN operator==(const _BoundaryEdge& other) const
    {
        return start == other.start && end == other.end;
    }

    const Vector2Dd &getStart() const { return start; }
    const Vector2Dd &getEnd() const { return end; }
};

class _InteriorConstraints;

// Splits long boundary edges into equal pieces close to the desired length.
// Edges are not split when the length is zero.
void insertBoundary(const ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh);

// Inserts the edges as constraints, divided as `insertBoundary` does, and the points as vertices.
void insertInteriorConstraints(const _InteriorConstraints& interior, double edgeLength, _ConstrainedMesh& mesh);

// Marks the faces of the region enclosed by the boundary as being in the domain. Without interior
// constraints every constrained edge is on the boundary, and the even-odd rule decides. With them,
// the faces are grouped in regions separated by constrained edges, and a point of each region is
// tested against the boundary.
void markDomain(const ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
    _ConstrainedMesh& mesh);

/// ARENA: `faceRef`: face of the `_CompactContainer` of the triangulation; valid until it is
/// erased.
double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle faceRef);
double interiorArea(const _ConstrainedMesh& mesh);

#endif
