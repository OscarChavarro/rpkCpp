#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/BinaryTreeNode.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include <math.h>

Polygon2D::Polygon2D() : currentLoopRef(NULL), headNode(NULL) { nextLoop(); }

Polygon2D::~Polygon2D()
{
    for (long int i = 0; i < loops.size(); i++) delete loops.get(i);
    setHeadNode(NULL);
}

void Polygon2D::addVertex(double x, double y, double r, double g, double b) { currentLoopRef->addVertex(x,y,r,g,b); }
void Polygon2D::addVertex(double x, double y) { currentLoopRef->addVertex(x,y); }
void Polygon2D::pushVertex(double x, double y) { currentLoopRef->pushVertex(x,y); }

void Polygon2D::nextLoop()
{
    currentLoopRef = new _Polygon2DContour();
    loops.add(currentLoopRef);
}

void Polygon2D::eraseLastLoop()
{
    if (loops.size() <= 1) return;
    /// BORROW: element of `loops`; valid in this function; never deleted here.
    _Polygon2DContour* lastRef = loops.get(loops.size() - 1);
    for (long int i = 0; i < loops.size(); ) {
        if (loops.get(i)->getExteriorContour() == lastRef) {
            delete loops.get(i);
            loops.remove(i);
        }
        else i++;
    }
    if (loops.size() > 1) {
        delete loops.get(loops.size() - 1);
        loops.remove(loops.size() - 1);
        currentLoopRef = loops.get(loops.size() - 1);
    }
    classifyContourHoles();
}

void Polygon2D::invert()
{
    for (long int i = 0; i < loops.size(); i++) {
        ArrayList<Vertex2D>& verts = loops.get(i)->getVertices();
        long int _n = verts.size();
        for (long int _i = 0; _i < _n / 2; _i++) {
            Vertex2D _tmp = verts.get(_i); verts.get(_i) = verts.get(_n - 1 - _i); verts.get(_n - 1 - _i) = _tmp;
        }
    }
}

double* Polygon2D::getMinMax() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    double minX = 1e308, minY = 1e308;
    double maxX = -1e308, maxY = -1e308;

    for (long int i = 0; i < loops.size(); i++) {
        for (long int j = 0; j < loops.get(i)->getVertices().size(); j++) {
            const Vertex2D& v = loops.get(i)->getVertices().get(j);
            if (v.getX() > maxX) maxX = v.getX();
            if (v.getX() < minX) minX = v.getX();
            if (v.getY() > maxY) maxY = v.getY();
            if (v.getY() < minY) minY = v.getY();
        }
    }

    minMax[0]=minX; minMax[1]=minY; minMax[2]=0;
    minMax[3]=maxX; minMax[4]=maxY; minMax[5]=0;
    return minMax;
}

/// BORROW: `loopRef`: valid during the call; never deleted here.
static BOOLEAN pointInLoop(const _Polygon2DContour* loopRef, double x, double y)
{
    BOOLEAN inside = FALSE;
    ArrayList<Vertex2D>& v = ((_Polygon2DContour*)(loopRef))->getVertices();
    long int n = v.size();
    if (n < 3) return FALSE;
    long int i, j;
    for (i = 0, j = n - 1; i < n; j = i++) {
        BOOLEAN inter = ((v.get(i).getY() > y) != (v.get(j).getY() > y)) &&
                     (x < (v.get(j).getX() - v.get(i).getX()) * (y - v.get(i).getY()) / ((v.get(j).getY() - v.get(i).getY()) + 1e-30) + v.get(i).getX());
        if (inter) inside = !inside;
    }
    return inside;
}

Ray* Polygon2D::doIntersectionFirstHit(const Ray& inOut_ray) const
{
    RayHit hit;
    if (doIntersectionFirstHit(inOut_ray, &hit) && hit.getRay() != NULL) {
        return new Ray(*hit.getRay());
    }
    return NULL;
}

BOOLEAN Polygon2D::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    if (Cpp98Support::abs(inRay.getDirection().z()) < VSDK::EPSILON) return FALSE;
    double t = -inRay.getOrigin().z() / inRay.getDirection().z();
    if (t < 0) return FALSE;

    Vector3Dd p = inRay.getOrigin().add(inRay.getDirection().multiply(t));
    BOOLEAN inside = FALSE;
    for (long int i = 0; i < loops.size(); i++) {
        if (pointInLoop(loops.get(i), p.x(), p.y())) {
            if (loops.get(i)->getExteriorContour() == NULL) inside = TRUE;
            else inside = FALSE;
        }
    }
    if (!inside) return FALSE;

    if (outHitRef != NULL) {
        if (outHitRef->shouldStoreRay() || outHitRef->needsAnySurfaceData()) outHitRef->setRay(inRay.withT(t));
        else outHitRef->setHitDistance(t);
        if (outHitRef->needsPoint()) outHitRef->setPoint(p);
        if (outHitRef->needsNormal()) outHitRef->setNormal(Vector3Dd(0,0,1));
    }
    return TRUE;
}

void Polygon2D::doExtraInformation(const Ray& inRay, double intT, RayHit* outDataRef) const
{
    if (outDataRef == NULL) return;
    outDataRef->setPoint(inRay.getOrigin().add(inRay.getDirection().multiply(intT)));
    outDataRef->setNormal(Vector3Dd(0,0,1));
}

BinaryTreeNode<_Polygon2DContour*>* Polygon2D::getHeadNode() { return headNode; }

/// OWN: `node`: deleted by the callee.
static void deleteTree(BinaryTreeNode<_Polygon2DContour*>* node)
{
    while (node != NULL) {
        /// BORROW: result of `BinaryTreeNode::getSibling`; valid in this function; never deleted
        /// here.
        BinaryTreeNode<_Polygon2DContour*>* siblingRef = node->getSibling();
        deleteTree(node->getChild());
        delete node;
        node = siblingRef;
    }
}

void Polygon2D::setHeadNode(BinaryTreeNode<_Polygon2DContour*>* node)
{
    if (node != headNode) deleteTree(headNode);
    headNode = node;
}

const Class Polygon2D::CLASS = { "Polygon2D", &Surface::CLASS };

const Class *
Polygon2D::getClass() const
{
    return &CLASS;
}

BOOLEAN Polygon2D::isPointOnSegment(const Vertex2D& p, const Vertex2D& a, const Vertex2D& b)
{
    double cross = (p.getY()-a.getY())*(b.getX()-a.getX()) - (p.getX()-a.getX())*(b.getY()-a.getY());
    if (fabs(cross) > 1e-12) return FALSE;
    double dot = (p.getX()-a.getX())*(b.getX()-a.getX()) + (p.getY()-a.getY())*(b.getY()-a.getY());
    if (dot < 0) return FALSE;
    double len2 = (b.getX()-a.getX())*(b.getX()-a.getX()) + (b.getY()-a.getY())*(b.getY()-a.getY());
    return dot <= len2;
}

signed char Polygon2D::isPointInsideContour(const Vertex2D& point, const ArrayList<Vertex2D>& polygon)
{
    BOOLEAN inside = FALSE;
    long int n = polygon.size();
    if (n < 3) return -1;
    long int i, j;
    for (i = 0, j = n - 1; i < n; j = i++) {
        Vertex2D vi = polygon.get(i);
        Vertex2D vj = polygon.get(j);
        if (isPointOnSegment(point, vj, vi)) return 0;
        BOOLEAN intersect = ((vi.getY() > point.getY()) != (vj.getY() > point.getY())) &&
                         (point.getX() < (vj.getX() - vi.getX()) * (point.getY() - vi.getY()) / ((vj.getY() - vi.getY()) + 1e-30) + vi.getX());
        if (intersect) inside = !inside;
    }
    return inside ? 1 : -1;
}

BOOLEAN Polygon2D::isContourInsideContour(const ArrayList<Vertex2D>& contour, const ArrayList<Vertex2D>& mainPolygon)
{
    for (long int i = 0; i < contour.size(); ++i) {
        signed char r = isPointInsideContour(contour.get(i), mainPolygon);
        if (r == 1) return TRUE;
        if (r == -1) return FALSE;
    }
    return FALSE;
}

void Polygon2D::classifyContourHoles()
{ long int i;
    for (i = 0; i < loops.size(); ++i) loops.get(i)->setExteriorContour(0);
    /// OWN: handed to `headNode`.
    BinaryTreeNode<_Polygon2DContour*>* root = new BinaryTreeNode<_Polygon2DContour*>(0);
    setHeadNode(root);
    for (i = 0; i < loops.size(); ++i) {
        /// BORROW: element of `loops`; valid in this function; never deleted here.
        _Polygon2DContour* aRef = loops.get(i);
        for (long int j = 0; j < loops.size(); ++j) {
            if (i == j) continue;
            /// BORROW: element of `loops`; valid in this function; never deleted here.
            _Polygon2DContour* bRef = loops.get(j);
            if (isContourInsideContour(aRef->getVertices(), bRef->getVertices())) {
                aRef->setExteriorContour(bRef);
                break;
            }
        }
    }
}
