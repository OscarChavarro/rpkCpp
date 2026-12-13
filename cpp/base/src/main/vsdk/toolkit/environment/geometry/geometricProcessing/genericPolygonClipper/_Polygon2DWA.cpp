#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.h"
const double _Polygon2DWA::MERGE_FRACTION = 0.0001;
const double _Polygon2DWA::COLLINEARITY_FRACTION = 0.000001;

_Polygon2DWA::_Polygon2DWA()
    : currentLoop(0), mergeDistance(MERGE_FRACTION), collinearityDistance(COLLINEARITY_FRACTION) { nextLoop(); }

_Polygon2DWA::_Polygon2DWA(const Polygon2D& polyToCopy, bool copyClean, double scale)
    : currentLoop(0), mergeDistance(MERGE_FRACTION * scale), collinearityDistance(COLLINEARITY_FRACTION * scale)
{
    bool oneOrMoreLoops = false;
    for (long int i = 0; i < polyToCopy.loops.size(); ++i) {
        _Polygon2DContour* contourToCopy = polyToCopy.loops.get(i);
        oneOrMoreLoops = true;
        nextLoop();
        if (contourToCopy->vertices.size() == 0) {
            if (copyClean) {
                loops.remove(loops.size() - 1);
                delete currentLoop;
                currentLoop = 0;
            }
            continue;
        }
        if (contourToCopy->vertices.size() == 1) {
            Vertex2D prevV = contourToCopy->vertices.get(0);
            addVertex(prevV.x, prevV.y, prevV.color.r(), prevV.color.g(), prevV.color.b());
        }
        else {
            Vertex2D prevV = contourToCopy->vertices.get(contourToCopy->vertices.size()-1);
            Vertex2D prevPV = contourToCopy->vertices.get(contourToCopy->vertices.size()-2);
            bool removeLast = false;
            bool isFirst = true;
            for (long int j = 0; j < contourToCopy->vertices.size(); ++j) {
                Vertex2D v = contourToCopy->vertices.get(j);
                if (copyClean) {
                    if (std::fabs(prevV.x-v.x) > mergeDistance || std::fabs(prevV.y-v.y) > mergeDistance) {
                        addVertex(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
                        if (areCollinearAndOposite2DVectors(prevPV, prevV, v)) {
                            if (isFirst) removeLast = true;
                            else if (currentLoop->vertices.size() >= 2) {
                                currentLoop->removeVertex(currentLoop->vertices.size()-2);
                            }
                        }
                        else prevPV = prevV;
                        prevV = v;
                    }
                    isFirst = false;
                }
                else addVertex(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
            }
            if (removeLast && currentLoop->vertices.size() > 0) {
                currentLoop->removeVertex(currentLoop->vertices.size()-1);
            }
            if (!copyClean && currentLoop->vertices.size() == 0) {
                Vertex2D p = contourToCopy->vertices.get(0);
                addVertex(p.x, p.y, p.color.r(), p.color.g(), p.color.b());
            }
        }
        if (copyClean) {
            double area = 0.0;
            _DoubleLinkedListNode<_VertexNode2D>* head = currentLoop->vertices.getHead();
            if (head) {
                _DoubleLinkedListNode<_VertexNode2D>* node = head;
                do {
                    area += (node->data.x - head->data.x) * (node->next->data.y - head->data.y) -
                        (node->data.y - head->data.y) * (node->next->data.x - head->data.x);
                    node = node->next;
                } while (node != head);
            }
            if (currentLoop->vertices.size() < 3 || area == 0.0) {
                loops.remove(loops.size() - 1);
                delete currentLoop;
                currentLoop = 0;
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
bool _Polygon2DWA::areCollinearAndOposite2DVectors(const Vertex2D& vEndA, const Vertex2D& vStartAB, const Vertex2D& vEndB)
{
    double ax = vEndA.x - vStartAB.x;
    double ay = vEndA.y - vStartAB.y;
    double bx = vEndB.x - vStartAB.x;
    double by = vEndB.y - vStartAB.y;
    double length = std::sqrt((bx - ax)*(bx - ax) + (by - ay)*(by - ay));
    return ax*bx + ay*by < 0 && std::fabs(ax*by - ay*bx) <= collinearityDistance*length;
}

void _Polygon2DWA::addVertex(double x, double y, double r, double g, double b) { currentLoop->addVertex(x,y,r,g,b); }
void _Polygon2DWA::addVertex(double x, double y) { currentLoop->addVertex(x,y); }
void _Polygon2DWA::nextLoop() { currentLoop = new _Polygon2DContourWA(); loops.add(currentLoop); }
