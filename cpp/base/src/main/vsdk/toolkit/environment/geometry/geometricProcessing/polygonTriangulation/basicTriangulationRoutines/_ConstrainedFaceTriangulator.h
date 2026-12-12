#ifndef CONSTRAINED_FACE_TRIANGULATOR_H
#define CONSTRAINED_FACE_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"

class Polygon2D;
class PolygonTriangulator;
class TriangulationConstraints;

// Constraints for the methods that only triangulate polygons: the interior is divided in faces
// along the segments (see `_ConstraintArrangement`), and the method triangulates each face. Parts
// of segments that do not separate two faces, and points inside of a face, are ignored.
class _ConstrainedFaceTriangulator {
public:
    static PolygonTriangulation triangulate(const PolygonTriangulator& method, const Polygon2D& polygon,
        const TriangulationConstraints& constraints);
};

#endif
