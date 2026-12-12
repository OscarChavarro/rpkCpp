#ifndef BOUNDARY_EXTRACTOR_H
#define BOUNDARY_EXTRACTOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"

class Polygon2D;

// Finds the edges that separate the interior of a polygon, defined by the even-odd
// rule, from its exterior. Contours that cross or overlap are split where they do.
class _BoundaryExtractor {
public:
    // Empty if the polygon has no interior.
    static java::ArrayList<_BoundaryEdge> extract(const Polygon2D& polygon);
};

#endif
