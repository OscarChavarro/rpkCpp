#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.h"
_Polygon2DWA::_Polygon2DWA() : currentLoopRef(0) { nextLoop(); }

_Polygon2DWA::_Polygon2DWA(const Polygon2D& polyToCopy, BOOLEAN copyClean) : currentLoopRef(0)
{
    BOOLEAN oneOrMoreLoops = FALSE;
    for (long int i = 0; i < polyToCopy.getLoops().size(); ++i) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* contourToCopyRef = polyToCopy.getLoops().get(i);
        oneOrMoreLoops = TRUE;
        nextLoop();
        if (contourToCopyRef->getVertices().size() == 0) continue;
        if (contourToCopyRef->getVertices().size() == 1) {
            Vertex2D prevV = contourToCopyRef->getVertices().get(0);
            addVertex(prevV.getX(), prevV.getY(), prevV.getColor().r(), prevV.getColor().g(), prevV.getColor().b());
        }
        else {
            Vertex2D prevV = contourToCopyRef->getVertices().get(contourToCopyRef->getVertices().size()-1);
            Vertex2D prevPV = contourToCopyRef->getVertices().get(contourToCopyRef->getVertices().size()-2);
            BOOLEAN removeLast = FALSE;
            BOOLEAN isFirst = TRUE;
            for (long int j = 0; j < contourToCopyRef->getVertices().size(); ++j) {
                Vertex2D v = contourToCopyRef->getVertices().get(j);
                if (copyClean) {
                    if (fabs(prevV.getX()-v.getX()) > 0.0001 || fabs(prevV.getY()-v.getY()) > 0.0001) {
                        addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
                        if (areCollinearAndOposite2DVectors(prevPV, prevV, v)) {
                            if (isFirst) removeLast = TRUE;
                            else currentLoopRef->removeVertex(currentLoopRef->getVertices().size()-2);
                        }
                        else prevPV = prevV;
                        prevV = v;
                    }
                    isFirst = FALSE;
                }
                else addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
            }
            if (removeLast) currentLoopRef->removeVertex(currentLoopRef->getVertices().size()-1);
            if (currentLoopRef->getVertices().size() == 0) {
                Vertex2D p = contourToCopyRef->getVertices().get(0);
                addVertex(p.getX(), p.getY(), p.getColor().r(), p.getColor().g(), p.getColor().b());
            }
        }
    }
    if (!oneOrMoreLoops) nextLoop();
}

_Polygon2DWA::~_Polygon2DWA()
{
    for (long int i = 0; i < loops.size(); ++i) delete loops.get(i);
}

/**
Tells if a vertex is between two others and on the line through them. The test
is a distance and not an angle: in a contour with many small edges, as a
circle, the angles are small but the vertices are needed.
*/
BOOLEAN _Polygon2DWA::areCollinearAndOposite2DVectors(const Vertex2D& vEndA, const Vertex2D& vStartAB, const Vertex2D& vEndB)
{
    double ax = vEndA.getX() - vStartAB.getX();
    double ay = vEndA.getY() - vStartAB.getY();
    double bx = vEndB.getX() - vStartAB.getX();
    double by = vEndB.getY() - vStartAB.getY();
    double length = sqrt((bx - ax)*(bx - ax) + (by - ay)*(by - ay));
    return ax*bx + ay*by < 0 && fabs(ax*by - ay*bx) <= 0.000001*length;
}

void _Polygon2DWA::addVertex(double x, double y, double r, double g, double b) { currentLoopRef->addVertex(x,y,r,g,b); }
void _Polygon2DWA::addVertex(double x, double y) { currentLoopRef->addVertex(x,y); }
void _Polygon2DWA::nextLoop() { currentLoopRef = new _Polygon2DContourWA(); loops.add(currentLoopRef); }
