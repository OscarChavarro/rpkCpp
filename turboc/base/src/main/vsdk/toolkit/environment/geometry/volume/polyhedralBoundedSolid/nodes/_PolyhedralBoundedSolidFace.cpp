#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/processing/ComputationalGeometry.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
double _PolyhedralBoundedSolidFace::boundaryLoopAreaMagnitude(
    _PolyhedralBoundedSolidLoop* loopRef)
{
    if (loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0) {
        return 0.0;
    }

    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = loopRef->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
    Vector3Dd normalAccumulator;
    do {
        Vector3Dd p = heRef->getStartingVertex()->getPosition();
        Vector3Dd q = heRef->next()->getStartingVertex()->getPosition();
        normalAccumulator = normalAccumulator.add(Vector3Dd(
            (p.y() - q.y()) * (p.z() + q.z()),
            (p.z() - q.z()) * (p.x() + q.x()),
            (p.x() - q.x()) * (p.y() + q.y())));
        heRef = heRef->next();
    } while (heRef != startRef);

    return normalAccumulator.length();
}

_PolyhedralBoundedSolidLoop* _PolyhedralBoundedSolidFace::selectLoopForPlaneCalculation(
    CircularArrayList<_PolyhedralBoundedSolidLoop*>& boundariesList)
{
    if (boundariesList.size() < 1) {
        return 0;
    }

    /// BORROW: `candidateRef`, result of `CircularArrayList::get`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidLoop* selectedLoopRef = boundariesList.get(0);
    double maxAreaMagnitude = boundaryLoopAreaMagnitude(selectedLoopRef);
    for (long int i = 1; i < boundariesList.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* candidateRef = boundariesList.get(i);
        double candidateAreaMagnitude = boundaryLoopAreaMagnitude(candidateRef);
        if (candidateAreaMagnitude > maxAreaMagnitude) {
            maxAreaMagnitude = candidateAreaMagnitude;
            selectedLoopRef = candidateRef;
        }
    }
    return selectedLoopRef;
}

InfinitePlane* _PolyhedralBoundedSolidFace::calculatePlaneByNewell(
    CircularArrayList<_PolyhedralBoundedSolidLoop*>& boundariesList,
    double tolerance)
{
    /// BORROW: result of `_PolyhedralBoundedSolidFace::selectLoopForPlaneCalculation`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidLoop* loopRef =
        selectLoopForPlaneCalculation(boundariesList);
    if (loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0) {
        return 0;
    }

    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
    /// BORROW: `heRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    int count = 0;

    do {
        Vector3Dd p = heRef->getStartingVertex()->getPosition();
        Vector3Dd q = heRef->next()->getStartingVertex()->getPosition();
        nx += (p.y() - q.y()) * (p.z() + q.z());
        ny += (p.z() - q.z()) * (p.x() + q.x());
        nz += (p.x() - q.x()) * (p.y() + q.y());
        cx += p.x();
        cy += p.y();
        cz += p.z();
        ++count;
        heRef = heRef->next();
    } while (heRef != startRef);

    if (count < 3) {
        return 0;
    }

    Vector3Dd normal(nx, ny, nz);
    double length = normal.length();
    if (length <= tolerance) {
        return 0;
    }
    // The Newell normal measures twice the area. Vector3Dd.normalized()
    // leaves vectors shorter than VSDK.EPSILON unchanged, so a face of a
    // model at 10^-3 got a plane with a normal of length 10^-6 and every
    // distance to it shrank a millionfold. Normalize explicitly.
    normal = normal.multiply(1.0 / length);

    Vector3Dd centroid(cx / count, cy / count, cz / count);
    return new InfinitePlane(normal, centroid);
}

_PolyhedralBoundedSolidFace::_PolyhedralBoundedSolidFace(
    PolyhedralBoundedSolid* parentRef,
    int inId)
    : id(inId), parentSolidRef(parentRef)
{
}

_PolyhedralBoundedSolidFace::~_PolyhedralBoundedSolidFace()
{
    for (long int i = 0; i < boundariesList.size(); ++i) {
        delete boundariesList.get(i);
    }
}

_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidFace::findHalfEdge(
    int vn1,
    int vn2)
{
    for (long int i = 0; i < boundariesList.size(); ++i) {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::halfEdgeVertices`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            boundariesList.get(i)->halfEdgeVertices(vn1, vn2);
        if (heRef != 0) return heRef;
    }
    return 0;
}

_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidFace::findHalfEdge(
    int vn1)
{
    for (long int i = 0; i < boundariesList.size(); ++i) {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::firstHalfEdgeAtVertex`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            boundariesList.get(i)->firstHalfEdgeAtVertex(vn1);
        if (heRef != 0) return heRef;
    }
    return 0;
}

Vector3Dd _PolyhedralBoundedSolidFace::containingPlaneNormal()
{
    /// OWN: deleted in this function.
    InfinitePlane* plane = getContainingPlane();
    Vector3Dd normal = plane->getNormal();
    delete plane;
    return normal;
}

BOOLEAN _PolyhedralBoundedSolidFace::hasContainingPlane()
{
    /// OWN: deleted in this function.
    InfinitePlane* plane = getContainingPlane();
    BOOLEAN present = plane != NULL;
    delete plane;
    return present;
}

InfinitePlane* _PolyhedralBoundedSolidFace::getContainingPlane()
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forFace(this);
    /// OWN: returned to the caller.
    InfinitePlane* plane =
        calculatePlaneByNewell(boundariesList, numericContext.bigEpsilon());
    if (plane == 0) {
        plane = calculatePlaneByCorner(numericContext.bigEpsilon());
    }
    return plane;
}

int _PolyhedralBoundedSolidFace::testPointInside(
    const Vector3Dd& p,
    double tolerance)
{
    return testPointInsideDetailed(p, tolerance).status();
}

int _PolyhedralBoundedSolidFace::testPointInside(
    const Vector3Dd& p,
    double tolerance,
    InfinitePlane* planeRef)
{
    return testPointInsideDetailed(p, tolerance, planeRef).status();
}

_PolyhedralBoundedSolidFace::PointInsideResult
_PolyhedralBoundedSolidFace::testPointInsideDetailed(
    const Vector3Dd& p,
    double tolerance)
{
    /// OWN: deleted in this function.
    InfinitePlane* plane = getContainingPlane();
    PointInsideResult result = testPointInsideDetailed(p, tolerance, plane);
    delete plane;
    return result;
}

_PolyhedralBoundedSolidFace::PointInsideResult
_PolyhedralBoundedSolidFace::testPointInsideDetailed(
    const Vector3Dd& p,
    double tolerance,
    InfinitePlane* planeRef)
{
    int nc;
    int sh;
    int nsh;
    ArrayList<double> polygon2Du;
    ArrayList<double> polygon2Dv;
    ArrayList<_PolyhedralBoundedSolidVertex*> polygon2Dvv;
    Vector3Dd projectedPoint;
    int dominantCoordinate;

    if (planeRef == 0) {
        return PointInsideResult(Geometry::OUTSIDE);
    }
    Vector3Dd n = planeRef->getNormal();

    if (Cpp98Support::abs(n.x()) >= Cpp98Support::abs(n.y()) &&
        Cpp98Support::abs(n.x()) >= Cpp98Support::abs(n.z())) {
        dominantCoordinate = 1;
    }
    else if (Cpp98Support::abs(n.y()) >= Cpp98Support::abs(n.x()) &&
             Cpp98Support::abs(n.y()) >= Cpp98Support::abs(n.z())) {
        dominantCoordinate = 2;
    }
    else {
        dominantCoordinate = 3;
    }

    long int i;
    for (i = 0; i < boundariesList.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = boundariesList.get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            loopRef != 0 ? loopRef->getBoundaryStartHalfEdge() : 0;
        if (heRef == 0) {
            return PointInsideResult(Geometry::OUTSIDE);
        }
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef = heRef;

        do {
            if (p.subtract(heRef->getStartingVertex()->getPosition()).length() <
                2 * tolerance) {
                return PointInsideResult(Geometry::LIMIT);
            }

            projectedPoint = dropCoordinate(
                heRef->getStartingVertex()->getPosition(), dominantCoordinate);
            polygon2Du.add(projectedPoint.x());
            polygon2Dv.add(projectedPoint.y());
            polygon2Dvv.add(heRef->getStartingVertex());

            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heOldRef = heRef;
            heRef = heRef->next();
            if (heRef == 0) {
                return PointInsideResult(Geometry::OUTSIDE);
            }

            projectedPoint = dropCoordinate(
                heRef->getStartingVertex()->getPosition(), dominantCoordinate);
            polygon2Du.add(projectedPoint.x());
            polygon2Dv.add(projectedPoint.y());
            polygon2Dvv.add(heRef->getStartingVertex());

            if (p.subtract(heRef->getStartingVertex()->getPosition()).length() <
                2 * tolerance) {
                return PointInsideResult(Geometry::LIMIT);
            }

            if (ComputationalGeometry::lineSegmentContainmentTest(
                    heOldRef->getStartingVertex()->getPosition(),
                    heRef->getStartingVertex()->getPosition(),
                    p,
                    tolerance) == Geometry::LIMIT) {
                return PointInsideResult(Geometry::LIMIT);
            }
        } while (heRef != heStartRef);
    }

    projectedPoint = dropCoordinate(p, dominantCoordinate);
    double u = projectedPoint.x();
    double v = projectedPoint.y();

    for (i = 0; i < polygon2Du.size(); ++i) {
        polygon2Du.set(i, polygon2Du.get(i) - u);
        polygon2Dv.set(i, polygon2Dv.get(i) - v);
    }
    nc = 0;

    for (i = 0; i < polygon2Du.size() - 1; i += 2) {
        double ua = polygon2Du.get(i);
        double va = polygon2Dv.get(i);
        double ub = polygon2Du.get(i + 1);
        double vb = polygon2Dv.get(i + 1);

        sh = va < 0 ? -1 : 1;
        nsh = vb < 0 ? -1 : 1;

        if (sh != nsh) {
            if (ua >= 0 && ub >= 0) {
                nc++;
            }
            else if (ua >= 0 || ub >= 0) {
                if (ua - va * (ub - ua) / (vb - va) > 0) {
                    nc++;
                }
            }
        }
    }

    if ((nc % 2) == 1) {
        return PointInsideResult(Geometry::INSIDE);
    }
    return PointInsideResult(Geometry::OUTSIDE);
}

InfinitePlane* _PolyhedralBoundedSolidFace::calculatePlaneByCorner(
    double tolerance)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forFace(this);
    double nonColinearDotTolerance = numericContext.coplanarDotTolerance();
    /// BORROW: result of `_PolyhedralBoundedSolidFace::selectLoopForPlaneCalculation`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidLoop* loopRef;
    /// BORROW: `heInferiorRef`, result of `_PolyhedralBoundedSolidHalfEdge::previous`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: `heRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heStartRef;
    /// BORROW: `heRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heInferiorRef;
    Vector3Dd p0;
    Vector3Dd p1;
    Vector3Dd a;
    Vector3Dd b;
    Vector3Dd n1;
    Vector3Dd temp;
    BOOLEAN readyVecA;
    BOOLEAN readyVecB;
    double dotP;
    unsigned char domPlane;
    Vector3Dd vPrev;
    Vector3Dd vNext;

    if (boundariesList.size() < 1) {
        return 0;
    }
    loopRef = selectLoopForPlaneCalculation(boundariesList);
    if (loopRef == 0) {
        return 0;
    }
    heRef = loopRef->getBoundaryStartHalfEdge();
    if (heRef == 0) {
        return 0;
    }
    heStartRef = heRef;

    readyVecA = FALSE;
    readyVecB = FALSE;

    do {
        p0 = heRef->getStartingVertex()->getPosition();
        p1 = heRef->next()->getStartingVertex()->getPosition();
        temp = p1.subtract(p0);
        if (!readyVecA) {
            if (temp.length() > tolerance) {
                a = temp.normalized();
                readyVecA = TRUE;
            }
        }
        else if (!readyVecB) {
            if (temp.length() > tolerance) {
                temp = temp.normalized();
                dotP = Cpp98Support::abs(temp.dotProduct(a));
                if (dotP < 1 - nonColinearDotTolerance) {
                    b = temp;
                    readyVecB = TRUE;
                }
            }
        }
        heRef = heRef->next();
    } while (heRef != heStartRef && !readyVecB);

    if (a.length() == 0 || b.length() == 0) {
        return 0;
    }

    n1 = a.crossProduct(b);
    if (loopRef->getHalfEdgesList().size() == 3) {
        return new InfinitePlane(n1.normalized(), p0);
    }

    if (Cpp98Support::abs(n1.z()) > Cpp98Support::abs(n1.x())) {
        if (Cpp98Support::abs(n1.z()) > Cpp98Support::abs(n1.y())) {
            domPlane = 1;
        }
        else {
            domPlane = 2;
        }
    }
    else if (Cpp98Support::abs(n1.x()) > Cpp98Support::abs(n1.y())) {
        domPlane = 3;
    }
    else {
        domPlane = 2;
    }

    heRef = loopRef->getBoundaryStartHalfEdge();
    heInferiorRef = heRef;
    heRef = heRef->next();
    while (heRef != heStartRef) {
        p0 = heRef->getStartingVertex()->getPosition();
        switch (domPlane) {
          case 1:
            if (p0.y() < heInferiorRef->getStartingVertex()->getPosition().y()) {
                heInferiorRef = heRef;
            }
            break;
          case 2:
            if (p0.z() < heInferiorRef->getStartingVertex()->getPosition().z()) {
                heInferiorRef = heRef;
            }
            break;
          case 3:
            if (p0.z() < heInferiorRef->getStartingVertex()->getPosition().z()) {
                heInferiorRef = heRef;
            }
            break;
        }
        heRef = heRef->next();
    }

    heRef = heInferiorRef;
    p0 = heInferiorRef->getStartingVertex()->getPosition();
    do {
        heRef = heRef->next();
        p1 = heRef->getStartingVertex()->getPosition();
        vNext = p1.subtract(p0);
        if (vNext.length() > tolerance) {
            vNext = vNext.normalized();
            break;
        }
    } while (heRef != heInferiorRef);

    heRef = heInferiorRef;
    do {
        heRef = heRef->previous();
        p1 = heRef->getStartingVertex()->getPosition();
        vPrev = p1.subtract(p0);
        if (vPrev.length() > tolerance) {
            vPrev = vPrev.normalized();
            dotP = Cpp98Support::abs(vPrev.dotProduct(vNext));
            if (dotP < 1 - nonColinearDotTolerance) {
                break;
            }
        }
    } while (heRef != heInferiorRef);

    n1 = vNext.crossProduct(vPrev);
    return new InfinitePlane(n1, p0);
}

Vector3Dd _PolyhedralBoundedSolidFace::dropCoordinate(
    const Vector3Dd& in,
    int coord) const
{
    switch (coord) {
      case 1:
        return Vector3Dd(in.y(), in.z(), 0);
      case 2:
        return Vector3Dd(in.x(), in.z(), 0);
      case 3:
      default:
        return Vector3Dd(in.x(), in.y(), 0);
    }
}

void _PolyhedralBoundedSolidFace::revert()
{
    for (long int i = 0; i < boundariesList.size(); ++i) {
        if (boundariesList.get(i) != 0) boundariesList.get(i)->revert();
    }
}
