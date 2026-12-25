#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
_Polygon2DContour::_Polygon2DContour() : exteriorContourRef(NULL), fleetingFlag(FALSE) {}

void _Polygon2DContour::addVertex(double x, double y, double r, double g, double b) { vertices.add(Vertex2D(x, y, r, g, b)); }
void _Polygon2DContour::addVertex(double x, double y) { vertices.add(Vertex2D(x, y)); }
void _Polygon2DContour::pushVertex(double x, double y) { vertices.add(0L, Vertex2D(x, y)); }

double* _Polygon2DContour::getMinMax() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    int size = (int)vertices.size();
    double minX, minY, maxX, maxY;

    if (size > 0) {
        minX = maxX = vertices.get(0).getX();
        minY = maxY = vertices.get(0).getY();
    }
    else {
        minX = minY = 1e308;
        maxX = maxY = -1e308;
    }

    for (int i = 1; i < size; i++) {
        const Vertex2D& v = vertices.get(i);
        if (v.getX() > maxX) maxX = v.getX();
        if (v.getX() < minX) minX = v.getX();
        if (v.getY() > maxY) maxY = v.getY();
        if (v.getY() < minY) minY = v.getY();
    }

    minMax[0] = minX; minMax[1] = minY; minMax[2] = 0;
    minMax[3] = maxX; minMax[4] = maxY; minMax[5] = 0;
    return minMax;
}

double _Polygon2DContour::calcMinMaxArea(BOOLEAN)
{
    /// OWN: deleted in this function.
    double* minMax = getMinMax();
    double area = (minMax[3]-minMax[0])*(minMax[4]-minMax[1]);
    delete[] minMax;
    return area;
}

_Polygon2DContour* _Polygon2DContour::getExteriorContour() { return exteriorContourRef; }
void _Polygon2DContour::setExteriorContour(_Polygon2DContour* contourRef) { exteriorContourRef = contourRef; }

int _Polygon2DContour::compareTo(_Polygon2DContour* objRef)
{
    double area = calcMinMaxArea(FALSE);
    double otherArea = objRef->calcMinMaxArea(FALSE);
    if (area == otherArea) return 0;
    if (area < otherArea) return -1;
    return 1;
}
