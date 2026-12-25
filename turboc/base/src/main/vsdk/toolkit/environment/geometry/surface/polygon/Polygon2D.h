#ifndef __POLYGON_2_D__
#define __POLYGON_2_D__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
// C++ port note: Vertex2D is complete here, as gcc 2.7.2 instantiates
// ArrayList<Vertex2D> where the parameters of isPointInsideContour name it
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
class _Polygon2DContour;
class Ray;
class RayHit;
template <class T> class BinaryTreeNode;

class Polygon2D : public Surface
{
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

private:
    /// OWN: elements deleted in `Polygon2D::eraseLastLoop`, `Polygon2D::~Polygon2D`.
    ArrayList<_Polygon2DContour*> loops;

private:
    /// ARENA: contour of `loops`, null when there is none; deleted with this polygon.
    _Polygon2DContour* currentLoopRef;
    /// OWN: root of the tree; deleted with the whole tree in `setHeadNode` when it is replaced, and in
    /// the destructor.
    BinaryTreeNode<_Polygon2DContour*>* headNode;

    static BOOLEAN isPointOnSegment(const Vertex2D& p, const Vertex2D& a, const Vertex2D& b);
    static BOOLEAN isContourInsideContour(const ArrayList<Vertex2D>& contour, const ArrayList<Vertex2D>& container);

public:
    Polygon2D();
    virtual ~Polygon2D();

    void addVertex(double x, double y, double r, double g, double b);
    void addVertex(double x, double y);
    void pushVertex(double x, double y);

    void nextLoop();
    void eraseLastLoop();
    void invert();
    void classifyContourHoles();

    static signed char isPointInsideContour(const Vertex2D& point, const ArrayList<Vertex2D>& contour);

    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOut_ray) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double intT, RayHit* outDataRef) const;

    /// ARENA (return): node of the tree of contours; deleted with the tree when it is replaced or
    /// in the destructor.
    BinaryTreeNode<_Polygon2DContour*>* getHeadNode();
    /// OWN: `headNode`: ownership of the whole tree passes to this object, which deletes the previous
    /// one.
    void setHeadNode(BinaryTreeNode<_Polygon2DContour*>* headNode);

    const ArrayList<_Polygon2DContour*> &getLoops() const { return loops; }
    ArrayList<_Polygon2DContour*> &getLoops() { return loops; }
private:
    // Not copyable: declared and not defined
    Polygon2D(const Polygon2D&);
    Polygon2D& operator=(const Polygon2D&);
};

#endif
