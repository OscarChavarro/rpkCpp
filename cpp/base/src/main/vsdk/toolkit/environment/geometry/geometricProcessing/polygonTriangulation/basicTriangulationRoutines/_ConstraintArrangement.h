#ifndef CONSTRAINT_ARRANGEMENT_H
#define CONSTRAINT_ARRANGEMENT_H

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintPiece.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_InteriorConstraints.h"

class Polygon2D;
class TriangulationConstraints;

// Arrangement of the contours of a polygon and of its constraints: the boundary of the interior
// (even-odd rule), the parts of the segments that lie in it, and the faces in which they divide
// it. It is what `_BoundaryExtractor` does without constraints, which are not counted: they do
// not change the interior.
class _ConstraintArrangement {
private:
    java::ArrayList<_BoundaryEdge> boundary;
    java::ArrayList<_ConstraintPiece> pieces;
    java::ArrayList<_BoundaryEdge> interiorEdges;
    java::ArrayList<Vector2Dd> interiorPoints;
    java::ArrayList<bool> segmentVerticesInDomain;
    java::ArrayList<bool> pointsInDomain;

    // Faces, as their loops one after the other: the vertices of a loop end at its entry of
    // loopEnds, and the loops of a face at its entry of faceEnds.
    java::ArrayList<Vector2Dd> loopVertices;
    java::ArrayList<int> loopEnds;
    java::ArrayList<int> faceEnds;

public:
    _ConstraintArrangement(const Polygon2D& polygon, const TriangulationConstraints& constraints);

    // Empty if the polygon has no interior.
    const java::ArrayList<_BoundaryEdge>& getBoundary() const;

    // Parts of segments in the interior or on the boundary.
    const java::ArrayList<_ConstraintPiece>& getPieces() const;

    // The pieces that are not on the boundary, and the points in the interior or on the boundary.
    _InteriorConstraints getInteriorConstraints() const;

    bool isSegmentVertexInDomain(int segmentIndex, int end) const;
    bool isPointInDomain(int pointIndex) const;

    // Faces of the interior divided by the segments. A part of a segment that does not separate
    // two faces, and a point inside of a face, do not change them.
    long getFaceCount() const;

    // Adds the loops of the face to the polygon, which must be new. The region is at the left of
    // each loop: the outer one is counterclockwise and the ones of the holes are clockwise.
    void buildFacePolygon(long faceIndex, Polygon2D& polygon) const;
};

#endif
