#ifndef __POLYGON_2_DWA__
#define __POLYGON_2_DWA__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DContourWA.h"
class _Polygon2DWA {
private:
    /// OWN: elements deleted in `_Polygon2DWA::~_Polygon2DWA`.
    ArrayList<_Polygon2DContourWA*> loops;

private:
    /// ARENA: contour of `loops`; deleted with this polygon.
    _Polygon2DContourWA* currentLoopRef;

    BOOLEAN areCollinearAndOposite2DVectors(const Vertex2D& vEndA, const Vertex2D& vStartAB, const Vertex2D& vEndB);

public:
    _Polygon2DWA();
    _Polygon2DWA(const Polygon2D& polyToCopy, BOOLEAN copyClean);
    ~_Polygon2DWA();

    void addVertex(double x, double y, double r, double g, double b);
    void addVertex(double x, double y);
    void nextLoop();

    const ArrayList<_Polygon2DContourWA*> &getLoops() const { return loops; }
    ArrayList<_Polygon2DContourWA*> &getLoops() { return loops; }
private:
    // Not copyable: declared and not defined
    _Polygon2DWA(const _Polygon2DWA&);
    _Polygon2DWA& operator=(const _Polygon2DWA&);
};

#endif
