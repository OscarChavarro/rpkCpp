#ifndef __POLYGON_2_DWA__
#define __POLYGON_2_DWA__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DContourWA.h"
class _Polygon2DWA {
public:
    java::ArrayList<_Polygon2DContourWA*> loops;

private:
    static const double MERGE_FRACTION;
    static const double COLLINEARITY_FRACTION;
    _Polygon2DContourWA* currentLoop;
    double mergeDistance;
    double collinearityDistance;

    bool areCollinearAndOposite2DVectors(const Vertex2D& vEndA, const Vertex2D& vStartAB, const Vertex2D& vEndB);

public:
    _Polygon2DWA();
    _Polygon2DWA(const Polygon2D& polyToCopy, bool copyClean, double scale = 1.0);
    ~_Polygon2DWA();

    void addVertex(double x, double y, double r, double g, double b);
    void addVertex(double x, double y);
    void nextLoop();
};

#endif
