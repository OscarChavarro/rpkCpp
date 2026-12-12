#ifndef __CONTOUR_DATA__
#define __CONTOUR_DATA__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

class _ContourData {
  public:
    java::ArrayList<_IndexedVertex> vertices;
    java::ArrayList<int> childContours;
    double signedArea;
    int parentContour;
    int depth;

    _ContourData() : vertices(), childContours(), signedArea(0.0),
        parentContour(-1), depth(-1) {}
};

#endif
