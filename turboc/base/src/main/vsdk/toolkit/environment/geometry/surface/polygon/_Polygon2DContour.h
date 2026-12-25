#ifndef __POLYGON_2_D_CONTOUR__
#define __POLYGON_2_D_CONTOUR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
class _Polygon2DContour
{
private:
    ArrayList<Vertex2D> vertices;
    // If this contour is a hole, exteriorContour is the contour that contains it.
private:
    /// ARENA: contour of `Polygon2D::loops`, null for an outer one; deleted with the polygon.
    _Polygon2DContour* exteriorContourRef;
private:
    BOOLEAN fleetingFlag; //Caution, not a long term flag.

public:
    _Polygon2DContour();

    void addVertex(double x, double y, double r, double g, double b);
    void addVertex(double x, double y);
    void pushVertex(double x, double y);

    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const;
    double calcMinMaxArea(BOOLEAN modifyState);

    /// ARENA (return): contour of `Polygon2D::loops`, null for an outer one; deleted with the
    /// polygon.
    _Polygon2DContour* getExteriorContour();
    /// ARENA: `exteriorContourRef`: contour of `Polygon2D::loops`, null for an outer one; deleted
    /// with the polygon.
    void setExteriorContour(_Polygon2DContour* exteriorContourRef);

    /// BORROW: `objRef`: valid during the call; never deleted here.
    int compareTo(_Polygon2DContour* objRef);

    const ArrayList<Vertex2D> &getVertices() const { return vertices; }
    ArrayList<Vertex2D> &getVertices() { return vertices; }
    BOOLEAN isFleetingFlag() const { return fleetingFlag; }
    void setFleetingFlag(BOOLEAN value) { fleetingFlag = value; }
};

#endif
