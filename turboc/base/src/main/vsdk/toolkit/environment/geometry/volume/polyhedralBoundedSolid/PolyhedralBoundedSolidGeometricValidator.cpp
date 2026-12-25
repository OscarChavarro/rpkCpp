#include <math.h>
#include <stdio.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "java/util/ArrayDeque.h"
#include "java/util/TreeMap.txx"
#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/Math.h"


typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;

static const double INVERTED_FACE_THRESHOLD = 0.5;

/// BORROW: `msgRef`: valid during the call; never deleted here.
static void append(String* msgRef, const String& text)
{
    if ( msgRef != 0 ) {
        *msgRef += text.c_str();
    }
}

static String str(int value)
{
    return Cpp98Support::toString(value);
}

/// BORROW: `planeRef`: valid during the call; never deleted here.
static int dominantCoordinateForPlane(const InfinitePlane* planeRef)
{
    Vector3Dd n = planeRef->getNormal();
    if ( fabs(n.x()) >= fabs(n.y()) && fabs(n.x()) >= fabs(n.z()) ) {
        return 1;
    }
    if ( fabs(n.y()) >= fabs(n.x()) && fabs(n.y()) >= fabs(n.z()) ) {
        return 2;
    }
    return 3;
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace* faceRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* plane = faceRef->getContainingPlane();
    int dominantCoordinate = dominantCoordinateForPlane(plane);
    delete plane;
    return dominantCoordinate;
}

static Vector2Dd projectPointTo2D(const Vector3Dd& in, int dominantCoordinate)
{
    if ( dominantCoordinate == 1 ) {
        return Vector2Dd(in.y(), in.z());
    }
    if ( dominantCoordinate == 2 ) {
        return Vector2Dd(in.x(), in.z());
    }
    return Vector2Dd(in.x(), in.y());
}

static double orientation2D(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    return (b.x()-a.x())*(c.y()-a.y()) - (b.y()-a.y())*(c.x()-a.x());
}

static double length2D(const Vector2Dd& a, const Vector2Dd& b)
{
    double dx = b.x() - a.x();
    double dy = b.y() - a.y();

    return Math::sqrt(dx * dx + dy * dy);
}

/**
True when `p` is within the tolerance of the segment. The distance to
the line is compared, so the answer does not depend on the length of the
segment.
*/
static BOOLEAN pointOnSegment2D(const Vector2Dd& p, const Vector2Dd& a, const Vector2Dd& b,
                      double linearTolerance)
{
    if ( fabs(orientation2D(a, b, p)) >
         linearTolerance * length2D(a, b) ) {
        return FALSE;
    }
    double minX = Math::min(a.x(), b.x()) - linearTolerance;
    double maxX = Math::max(a.x(), b.x()) + linearTolerance;
    double minY = Math::min(a.y(), b.y()) - linearTolerance;
    double maxY = Math::max(a.y(), b.y()) + linearTolerance;
    return p.x() >= minX && p.x() <= maxX && p.y() >= minY && p.y() <= maxY;
}

/** True when the line from `a` to `b` separates `p` from `q` clearly. */
static BOOLEAN pointsOnBothSides2D(const Vector2Dd& p, const Vector2Dd& q,
                         const Vector2Dd& a, const Vector2Dd& b,
                         double linearTolerance)
{
    double tolerance = linearTolerance * length2D(a, b);
    double sideOfP = orientation2D(a, b, p);
    double sideOfQ = orientation2D(a, b, q);

    return (sideOfP > tolerance && sideOfQ < -tolerance) ||
           (sideOfP < -tolerance && sideOfQ > tolerance);
}

static BOOLEAN segmentsIntersect2D(const Vector2Dd& a1, const Vector2Dd& a2,
                         const Vector2Dd& b1, const Vector2Dd& b2,
                         const ToleranceContext& numericContext)
{
    double linearTolerance =
        PolyhedralBoundedSolidNumericPolicy::linearTolerance2D(numericContext);

    if ( pointsOnBothSides2D(b1, b2, a1, a2, linearTolerance) &&
         pointsOnBothSides2D(a1, a2, b1, b2, linearTolerance) ) {
        return TRUE;
    }

    return pointOnSegment2D(b1, a1, a2, linearTolerance) ||
           pointOnSegment2D(b2, a1, a2, linearTolerance) ||
           pointOnSegment2D(a1, b1, b2, linearTolerance) ||
           pointOnSegment2D(a2, b1, b2, linearTolerance);
}

/**
Two edges of one face that meet at a vertex of the solid. A boundary can
pass more than once through a vertex: two corners of a face that touch
there, with the surface of the solid going above one side and below the
other. The edges must have nothing else in common.
*/
/// BORROW: `heARef`, `heBRef`: valid during the call; never deleted here.
static BOOLEAN edgesMeetOnlyAtSharedVertex(_PolyhedralBoundedSolidHalfEdge* heARef,
                                 _PolyhedralBoundedSolidHalfEdge* heBRef,
                                 int dominantCoordinate,
                                 const ToleranceContext& numericContext)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a1Ref = heARef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a2Ref = heARef->next()->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b1Ref = heBRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b2Ref = heBRef->next()->getStartingVertex();
    /// BORROW: `a1Ref`, `a2Ref`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* sharedRef;

    if ( a1Ref == b1Ref || a1Ref == b2Ref ) {
        sharedRef = a1Ref;
    }
    else if ( a2Ref == b1Ref || a2Ref == b2Ref ) {
        sharedRef = a2Ref;
    }
    else {
        return FALSE;
    }
    Vector2Dd p = projectPointTo2D(sharedRef->getPosition(), dominantCoordinate);
    Vector2Dd a = projectPointTo2D(
        (sharedRef == a1Ref ? a2Ref : a1Ref)->getPosition(), dominantCoordinate);
    Vector2Dd b = projectPointTo2D(
        (sharedRef == b1Ref ? b2Ref : b1Ref)->getPosition(), dominantCoordinate);
    double linearTolerance =
        PolyhedralBoundedSolidNumericPolicy::linearTolerance2D(numericContext);

    return !pointOnSegment2D(a, p, b, linearTolerance) &&
           !pointOnSegment2D(b, p, a, linearTolerance);
}

/**
Tolerances to look for elements that touch or cross each other: a tenth
of the usual ones. The set operations can leave details as small as the
usual ones, which must not be taken for contacts.
*/
static ToleranceContext contactContext(const ToleranceContext& numericContext)
{
    return PolyhedralBoundedSolidNumericPolicy::fromScale(
        0.1 * numericContext.modelScale());
}

/// BORROW: `faceRef`, `loopRef`, `msgRef`: valid during the call; never deleted here.
static BOOLEAN loopHasSelfIntersection(_PolyhedralBoundedSolidFace* faceRef,
                             _PolyhedralBoundedSolidLoop* loopRef,
                             const ToleranceContext& numericContext,
                             String* msgRef)
{
    long int n = loopRef->getHalfEdgesList().size();
    if ( n < 3 ) {
        append(msgRef, "  - Face [" + str(faceRef->getId()) +
            "] has a loop with fewer than 3 edges.\n");
        return TRUE;
    }

    int dominantCoordinate = dominantCoordinateForFace(faceRef);
    long int i;
    long int j;
    for ( i = 0; i < n; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heARef = loopRef->getHalfEdgesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heANextRef = heARef->next();
        if ( heANextRef == 0 ) {
            append(msgRef, "  - Face [" + str(faceRef->getId()) +
                "] has a non-closed loop during strict validation.\n");
            return TRUE;
        }
        Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(), dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heANextRef->getStartingVertex()->getPosition(), dominantCoordinate);

        for ( j = i+1; j < n; j++ ) {
            if ( j == (i+1)%n || i == (j+1)%n ) {
                continue;
            }
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heBRef = loopRef->getHalfEdgesList().get(j);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heBNextRef = heBRef->next();
            if ( heBNextRef == 0 ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has a non-closed loop during strict validation.\n");
                return TRUE;
            }
            Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(), dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(heBNextRef->getStartingVertex()->getPosition(), dominantCoordinate);

            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                 !edgesMeetOnlyAtSharedVertex(heARef, heBRef,
                     dominantCoordinate, numericContext) ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has a self-intersecting loop.\n");
                return TRUE;
            }
        }
    }
    return FALSE;
}

/// BORROW: `faceRef`, `loopARef`, `loopBRef`, `msgRef`: valid during the call; never deleted here.
static BOOLEAN loopsIntersect(_PolyhedralBoundedSolidFace* faceRef,
                    _PolyhedralBoundedSolidLoop* loopARef,
                    _PolyhedralBoundedSolidLoop* loopBRef,
                    const ToleranceContext& numericContext,
                    String* msgRef)
{
    int dominantCoordinate = dominantCoordinateForFace(faceRef);
    long int i;
    long int j;
    for ( i = 0; i < loopARef->getHalfEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heARef = loopARef->getHalfEdgesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heANextRef = heARef->next();
        if ( heANextRef == 0 ) {
            append(msgRef, "  - Face [" + str(faceRef->getId()) +
                "] has a non-closed loop during strict validation.\n");
            return TRUE;
        }
        Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(), dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heANextRef->getStartingVertex()->getPosition(), dominantCoordinate);

        for ( j = 0; j < loopBRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heBRef = loopBRef->getHalfEdgesList().get(j);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heBNextRef = heBRef->next();
            if ( heBNextRef == 0 ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has a non-closed loop during strict validation.\n");
                return TRUE;
            }
            Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(), dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(heBNextRef->getStartingVertex()->getPosition(), dominantCoordinate);
            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                 !edgesMeetOnlyAtSharedVertex(heARef, heBRef,
                     dominantCoordinate, numericContext) ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] has intersecting loops.\n");
                return TRUE;
            }
        }
    }
    return FALSE;
}

/// BORROW: `faceRef`, `msgRef`: valid during the call; never deleted here.
static BOOLEAN faceAgreesWithNeighbours(_PolyhedralBoundedSolidFace* faceRef, String* msgRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* planeF;
    Vector3Dd nF;
    long int i;
    long int j;
    int neighbourCount;
    int anomalousCount;
    double worstDot;

    if ( faceRef == 0 || faceRef->getBoundariesList().size() == 0 ) {
        return TRUE;
    }
    planeF = faceRef->getContainingPlane();
    if ( planeF == 0 ) {
        return TRUE;
    }
    nF = planeF->getNormal();
    delete planeF;
    neighbourCount = 0;
    anomalousCount = 0;
    worstDot = 1.0;
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef == 0 ) {
            continue;
        }
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getHalfEdgesList().get(j);
            if ( heRef == 0 || heRef->mirrorHalfEdge() == 0 ||
                 heRef->mirrorHalfEdge()->getParentLoop() == 0 ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this
            /// function; never deleted here.
            _PolyhedralBoundedSolidFace* neighbourRef =
                heRef->mirrorHalfEdge()->getParentLoop()->getParentFace();
            if ( neighbourRef == 0 || neighbourRef == faceRef ) {
                continue;
            }
            /// OWN: deleted in this function.
            InfinitePlane* planeN = neighbourRef->getContainingPlane();
            if ( planeN == 0 ) {
                continue;
            }
            Vector3Dd nN = planeN->getNormal();
            delete planeN;
            neighbourCount++;
            double dot = nF.dotProduct(nN);
            if ( dot < worstDot ) {
                worstDot = dot;
            }
            if ( dot < -INVERTED_FACE_THRESHOLD ) {
                anomalousCount++;
            }
        }
    }
    // Flag only when EVERY neighbour disagrees strongly (consistent
    // inversion sign).  A single sharp dihedral is not enough.
    if ( neighbourCount >= 2 && anomalousCount == neighbourCount ) {
        char worst[64];
        snprintf(worst, sizeof(worst), "%.3f", worstDot);
        append(msgRef, "  - Face [" + str(faceRef->getId()) + "] is opposed to all " +
            str(neighbourCount) + " neighbours (worst cos=" + worst + ")\n");
        return FALSE;
    }
    return TRUE;
}

/** True when all the vertices of the face are within the tolerance. */
/// BORROW: `faceRef`, `planeRef`: valid during the call; never deleted here.
static BOOLEAN faceIsOnPlane(_PolyhedralBoundedSolidFace* faceRef, InfinitePlane* planeRef,
                   const ToleranceContext& numericContext)
{
    int i;
    int j;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            if ( fabs(planeRef->pointDistance(
                     loopRef->getHalfEdgesList().get(j)->getStartingVertex()->getPosition())) >
                 numericContext.bigEpsilon() ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

/**
True when all the vertices of one of the faces are within the tolerance
of the plane of the other. An angle would not do: two big faces can make
a small one and be far apart away from their common edge.
*/
/// BORROW: `faceARef`, `faceBRef`, `planeARef`, `planeBRef`: valid during the call; never deleted
/// here.
static BOOLEAN facesAreCoplanar(_PolyhedralBoundedSolidFace* faceARef,
                      _PolyhedralBoundedSolidFace* faceBRef,
                      InfinitePlane* planeARef, InfinitePlane* planeBRef,
                      const ToleranceContext& numericContext)
{
    return planeARef != 0 && planeBRef != 0 &&
        (faceIsOnPlane(faceARef, planeBRef, numericContext) ||
         faceIsOnPlane(faceBRef, planeARef, numericContext));
}

/// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
static BOOLEAN segmentSharesEndpoint(_PolyhedralBoundedSolidHalfEdge* aRef,
                           _PolyhedralBoundedSolidHalfEdge* bRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* anRef = aRef->next();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* bnRef = bRef->next();
    if ( anRef == 0 || bnRef == 0 ) {
        return FALSE;
    }
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a0Ref = aRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* a1Ref = anRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b0Ref = bRef->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* b1Ref = bnRef->getStartingVertex();
    return a0Ref == b0Ref || a0Ref == b1Ref || a1Ref == b0Ref || a1Ref == b1Ref;
}

/// BORROW: `vRef`, `faceRef`, `faceGeometryRef`: valid during the call; never deleted here.
static BOOLEAN vertexStrictlyInsideFace(_PolyhedralBoundedSolidVertex* vRef,
                              _PolyhedralBoundedSolidFace* faceRef,
                              const PolyhedralBoundedSolidFaceGeometry* faceGeometryRef,
                              const ToleranceContext& numericContext)
{
    /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this function;
    /// never deleted here.
    InfinitePlane* planeRef = faceGeometryRef->getPlane();
    if ( planeRef->doContainmentTest(vRef->getPosition(),
        numericContext.bigEpsilon()) != Geometry::LIMIT ) {
        return FALSE;
    }
    if ( faceGeometryRef->projectionExcludes(vRef->getPosition(),
             numericContext.bigEpsilon()) ) {
        return FALSE;
    }
    return faceRef->testPointInside(vRef->getPosition(), numericContext.bigEpsilon(),
        planeRef) == Geometry::INSIDE;
}

/// BORROW: `heRef`, `faceRef`, `faceGeometryRef`: valid during the call; never deleted here.
static BOOLEAN edgePiercesFaceInterior(_PolyhedralBoundedSolidHalfEdge* heRef,
                             _PolyhedralBoundedSolidFace* faceRef,
                             const PolyhedralBoundedSolidFaceGeometry* faceGeometryRef,
                             const ToleranceContext& numericContext)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
    /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this function;
    /// never deleted here.
    InfinitePlane* planeRef = faceGeometryRef->getPlane();
    if ( nextRef == 0 || planeRef == 0 ) {
        return FALSE;
    }

    Vector3Dd p0 = heRef->getStartingVertex()->getPosition();
    Vector3Dd p1 = nextRef->getStartingVertex()->getPosition();
    double d0 = planeRef->pointDistance(p0);
    double d1 = planeRef->pointDistance(p1);

    if ( fabs(d0) <= numericContext.bigEpsilon() &&
         fabs(d1) <= numericContext.bigEpsilon() ) {
        return FALSE;
    }
    if ( d0*d1 > 0 ) {
        return FALSE;
    }

    double denom = d0 - d1;
    if ( PolyhedralBoundedSolidNumericPolicy::isZero(denom, numericContext) ) {
        return FALSE;
    }
    double t = d0 / denom;
    if ( !PolyhedralBoundedSolidNumericPolicy
        ::unitIntervalContainsStrictly(t, numericContext) ) {
        return FALSE;
    }

    Vector3Dd p = p0.add(p1.subtract(p0).multiply(t));
    if ( faceGeometryRef->projectionExcludes(p, numericContext.bigEpsilon()) ) {
        return FALSE;
    }
    return faceRef->testPointInside(p, numericContext.bigEpsilon(), planeRef) ==
        Geometry::INSIDE;
}

/// BORROW: `msgRef`, `faceARef`, `faceBRef`: valid during the call; never deleted here.
static void appendImproperIntersection(String* msgRef,
    _PolyhedralBoundedSolidFace* faceARef, _PolyhedralBoundedSolidFace* faceBRef)
{
    append(msgRef, "  - Faces [" + str(faceARef->getId()) + "] and [" + str(faceBRef->getId()) +
        "] intersect improperly.\n");
}

/// BORROW: `faceARef`, `faceBRef`, `geometryARef`, `geometryBRef`, `msgRef`: valid during the call;
/// never deleted here.
static BOOLEAN facesHaveImproperIntersection(_PolyhedralBoundedSolidFace* faceARef,
                                   _PolyhedralBoundedSolidFace* faceBRef,
                                   const PolyhedralBoundedSolidFaceGeometry* geometryARef,
                                   const PolyhedralBoundedSolidFaceGeometry* geometryBRef,
                                   const ToleranceContext& numericContext,
                                   String* msgRef)
{
    long int i;
    long int j;
    long int k;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;

    for ( i = 0; i < faceARef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceARef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            heRef = loopRef->getHalfEdgesList().get(j);
            if ( geometryBRef->getPlane() != 0 &&
                 vertexStrictlyInsideFace(heRef->getStartingVertex(), faceBRef,
                                          geometryBRef, numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return TRUE;
            }
            if ( edgePiercesFaceInterior(heRef, faceBRef, geometryBRef,
                                         numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return TRUE;
            }
        }
    }

    for ( i = 0; i < faceBRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceBRef->getBoundariesList().get(i);
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            heRef = loopRef->getHalfEdgesList().get(j);
            if ( geometryARef->getPlane() != 0 &&
                 vertexStrictlyInsideFace(heRef->getStartingVertex(), faceARef,
                                          geometryARef, numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return TRUE;
            }
            if ( edgePiercesFaceInterior(heRef, faceARef, geometryARef,
                                         numericContext) ) {
                appendImproperIntersection(msgRef, faceARef, faceBRef);
                return TRUE;
            }
        }
    }

    if ( facesAreCoplanar(faceARef, faceBRef, geometryARef->getPlane(),
             geometryBRef->getPlane(), numericContext) ) {
        int dominantCoordinate = dominantCoordinateForFace(faceARef);
        for ( i = 0; i < faceARef->getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopARef = faceARef->getBoundariesList().get(i);
            for ( j = 0; j < loopARef->getHalfEdgesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* heARef = loopARef->getHalfEdgesList().get(j);
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
                /// function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* heANextRef = heARef->next();
                if ( heANextRef == 0 ) {
                    continue;
                }
                Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(), dominantCoordinate);
                Vector2Dd a2 = projectPointTo2D(heANextRef->getStartingVertex()->getPosition(), dominantCoordinate);

                for ( k = 0; k < faceBRef->getBoundariesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidLoop* loopBRef = faceBRef->getBoundariesList().get(k);
                    for ( long int m = 0; m < loopBRef->getHalfEdgesList().size(); m++ ) {
                        /// BORROW: result of `CircularArrayList::get`; valid in this function;
                        /// never deleted here.
                        _PolyhedralBoundedSolidHalfEdge* heBRef = loopBRef->getHalfEdgesList().get(m);
                        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
                        /// function; never deleted here.
                        _PolyhedralBoundedSolidHalfEdge* heBNextRef = heBRef->next();
                        if ( heBNextRef == 0 ) {
                            continue;
                        }
                        if ( heARef->getParentEdge() == heBRef->getParentEdge() ) {
                            continue;
                        }
                        Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(), dominantCoordinate);
                        Vector2Dd b2 = projectPointTo2D(heBNextRef->getStartingVertex()->getPosition(), dominantCoordinate);
                        if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                             !segmentSharesEndpoint(heARef, heBRef) ) {
                            appendImproperIntersection(msgRef, faceARef, faceBRef);
                            return TRUE;
                        }
                    }
                }
            }
        }
    }

    return FALSE;
}


BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(
    ArrayList<Vector3Dd>& points)
{
    return validateFacePointsAreCoplanar(points,
        PolyhedralBoundedSolidNumericPolicy::forPoints(points));
}

/**
Implements the coplanarity precondition needed before applying the face
equation ideas of [MANT1988].13.1 to a polyhedral face from
[MANT1988].10.2.1. As in Java, the reference plane is the one defined by the
last valid point triple found.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(
    ArrayList<Vector3Dd>& points,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    if ( points.size() < 3 ) {
        return FALSE;
    }

    Vector3Dd p0;
    Vector3Dd p1;
    Vector3Dd p2;
    p0 = points.get(0);
    BOOLEAN foundSeparatedPair = FALSE;

    long int i;
    for ( i = 1; i < points.size(); i++ ) {
        p1 = points.get(i);
        if ( PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                 p0, p1, numericContext) ) {
            foundSeparatedPair = TRUE;
            break;
        }
    }
    if ( !foundSeparatedPair ) {
        return FALSE;
    }

    Vector3Dd a;
    Vector3Dd b;
    Vector3Dd n;
    double aDotB;
    /// OWN: deleted in this function.
    InfinitePlane* facePlane = 0;
    long int j;
    long int k;

    // The plane is the one of the last pair (i, j), in ascending
    // order, whose first admissible third point k is not collinear
    // with it. The pairs are visited from the last one backwards and
    // the search stops at the first that gives a plane: the same
    // plane as visiting every pair and keeping the last one, which
    // took a time cubic in the number of points (performance.md).
    for ( i = points.size() - 1; i >= 0 && facePlane == 0; i-- ) {
        for ( j = points.size() - 1; j >= 0 && facePlane == 0; j-- ) {
            for ( k = 0; k < points.size(); k++ ) {
                if ( i == j || i == k || j == k ) {
                    continue;
                }
                p0 = points.get(i);
                p1 = points.get(j);
                p2 = points.get(k);
                if ( PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                         p0, p2, numericContext) &&
                     PolyhedralBoundedSolidNumericPolicy::pointsSeparated(
                         p1, p2, numericContext) ) {
                    a = p2.subtract(p0);
                    b = p1.subtract(p0);
                    a = a.normalized();
                    b = b.normalized();
                    aDotB = fabs(a.dotProduct(b));
                    if ( aDotB < 1.0 - numericContext.unitVectorTolerance() ) {
                        n = a.crossProduct(b);
                        n = n.normalized();
                        delete facePlane;
                        facePlane = new InfinitePlane(n, p0);
                    }
                    break;
                }
            }
        }
    }

    if ( facePlane == 0 ) {
        return FALSE;
    }

    BOOLEAN coplanar = TRUE;
    for ( i = 1; i < points.size(); i++ ) {
        p0 = points.get(i);
        if ( facePlane->doContainmentTest(p0, numericContext.epsilon()) !=
             Geometry::LIMIT ) {
            coplanar = FALSE;
            break;
        }
    }

    delete facePlane;
    return coplanar;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::extractPointsFromFace(
    _PolyhedralBoundedSolidFace* faceRef,
    ArrayList<Vector3Dd>& outPoints)
{
    long int j;

    for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef;

        loopRef = faceRef->getBoundariesList().get(j);
        heRef = loopRef->getBoundaryStartHalfEdge();
        if ( heRef == 0 ) {
            return FALSE;
        }
        heStartRef = heRef;
        do {
            heRef = heRef->next();
            if ( heRef == 0 ) {
                return FALSE;
            }
            outPoints.add(heRef->getStartingVertex()->getPosition());
        } while ( heRef != heStartRef );
    }
    return TRUE;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
    _PolyhedralBoundedSolidFace* faceRef)
{
    return validateFaceIsPlanar(faceRef,
        PolyhedralBoundedSolidNumericPolicy::forFace(faceRef));
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
    _PolyhedralBoundedSolidFace* faceRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    ArrayList<Vector3Dd> points;
    return extractPointsFromFace(faceRef, points) &&
        validateFacePointsAreCoplanar(points, numericContext);
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    return validateAllFacesPlanarityAndPlanes(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Applies the face-planarity and face-equation checks corresponding to
[MANT1988].10.2.1 and [MANT1988].13.1 to every face of the solid.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    return validateAllFacesPlanarityAndPlanes(solidRef, numericContext, FALSE, msgRef);
}

/**
As the overload without the flag; with it, a face without area (below
collapsedFaceAreaThreshold) needs no plane.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    BOOLEAN acceptingFacesWithoutArea,
    String* msgRef)
{
    long int i;
    BOOLEAN test = TRUE;
    double areaThreshold = collapsedFaceAreaThreshold(numericContext);
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( acceptingFacesWithoutArea && faceArea(faceRef) < areaThreshold ) {
            continue;
        }
        if ( validateFaceIsPlanar(faceRef, numericContext) ) {
            /// OWN: deleted in this function.
            InfinitePlane* plane = faceRef->getContainingPlane();
            if ( plane == 0 ) {
                append(msgRef, "  - Face [" + str(faceRef->getId()) +
                    "] was not able to compute containing plane\n");
                test = FALSE;
            }
            delete plane;
        }
        else {
            append(msgRef, "  - Face [" + str(faceRef->getId()) + "] is not coplanar\n");
            test = FALSE;
        }
    }
    return test;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
    PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    return validateConsistentFaceOrientations(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Heuristic check for the consistent face-orientation invariant required by
the 2-manifold boundary model of [MANT1988].10.2.1: each face plane normal is
compared against the normals of its neighbours through shared edges, and a
face is flagged only when it is strongly opposed to all of them.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    long int i;
    BOOLEAN test;

    (void)numericContext;
    if ( solidRef == 0 || solidRef->getPolygonsList().size() == 0 ) {
        return TRUE;
    }
    test = TRUE;
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        if ( !faceAgreesWithNeighbours(faceRef, msgRef) ) {
            test = FALSE;
        }
    }
    return test;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(
    PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    return validateLoopsStrict(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Enforces strict geometric loop consistency for the planar polygons assumed
by [MANT1988].10.2.1 and manipulated by the geometric tools of chapter
[MANT1988].13.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    ToleranceContext contact = contactContext(numericContext);
    long int i;
    long int j;
    long int k;
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// OWN: deleted in this function.
        InfinitePlane* plane = faceRef->getContainingPlane();
        if ( plane == 0 ) {
            append(msgRef, "  - Face [" + str(faceRef->getId()) +
                "] has no containing plane for strict checks.\n");
            return FALSE;
        }
        delete plane;

        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopHasSelfIntersection(faceRef, loopRef, contact, msgRef) ) {
                return FALSE;
            }
        }
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            for ( k = j+1; k < faceRef->getBoundariesList().size(); k++ ) {
                if ( loopsIntersect(faceRef, faceRef->getBoundariesList().get(j),
                                    faceRef->getBoundariesList().get(k),
                                    contact, msgRef) ) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
    PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    return validateFaceIntersectionsStrict(solidRef,
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef), msgRef);
}

/**
Applies strict face/face intersection checks to preserve the validity
condition from [MANT1988].15.2, criterion 3, using predicates from chapter
[MANT1988].13.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    ToleranceContext contact = contactContext(numericContext);
    int i;
    int j;
    int n = solidRef->getPolygonsList().size();
    BOOLEAN ok = TRUE;
    ArrayList<_PolyhedralBoundedSolidFace*> faces;
    ArrayList<PolyhedralBoundedSolidFaceGeometry*> geometry;
    ArrayList<double> margin;

    // Stage G (Fable5.2Analysis.md): planes are computed once per pass
    // instead of once per face pair and per point, and face pairs whose
    // grown boxes are apart are skipped. Every improper intersection has
    // a witness point that lies in both grown boxes: a vertex of one face
    // inside the other, the point where an edge pierces a face, or a
    // crossing of two coplanar edges.
    PolyhedralBoundedSolidFaceGeometry::of(solidRef, geometry);
    for ( i = 0; i < n; i++ ) {
        faces.add(solidRef->getPolygonsList().get(i));
        margin.add(geometry.get(i)->containmentMargin(
            contact.bigEpsilon()));
    }
    for ( i = 0; i < n && ok; i++ ) {
        for ( j = i+1; j < n; j++ ) {
            if ( geometry.get(i)->boxSeparatedFrom(geometry.get(j),
                     margin.get(i) + margin.get(j)) ) {
                continue;
            }
            if ( facesHaveImproperIntersection(faces.get(i), faces.get(j),
                     geometry.get(i), geometry.get(j), contact, msgRef) ) {
                ok = FALSE;
                break;
            }
        }
    }
    PolyhedralBoundedSolidFaceGeometry::dispose(geometry);
    return ok;
}

/**
Area below which a face is collapsed: VSDK.EPSILON scaled by the square
of the model scale, so that it equals EPSILON for models of unit size and
is invariant under a uniform change of units.
*/
double PolyhedralBoundedSolidGeometricValidator::collapsedFaceAreaThreshold(
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext)
{
    return VSDK::EPSILON * numericContext.modelScale() *
        numericContext.modelScale();
}

/**
Area of a face: half the length of the Newell vector summed over all its
loops, so inner loops (holes, oriented the other way) are subtracted.
*/
double PolyhedralBoundedSolidGeometricValidator::faceArea(
    _PolyhedralBoundedSolidFace* faceRef)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    long int i;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        /// BORROW: `startRef`, `nextRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;
        if ( loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0 ) {
            continue;
        }
        startRef = loopRef->getBoundaryStartHalfEdge();
        heRef = startRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* nextRef = heRef->next();
            if ( nextRef == 0 ) {
                break;
            }
            Vector3Dd p = heRef->getStartingVertex()->getPosition();
            Vector3Dd q = nextRef->getStartingVertex()->getPosition();
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
            heRef = nextRef;
        } while ( heRef != startRef );
    }
    return 0.5 * sqrt(nx * nx + ny * ny + nz * nz);
}

/**
Rejects collapsed laminae. A lamina is a shell made of exactly two faces
(which then share all their edges, back to back); it has zero volume and
is a valid result. It is collapsed when its area is below
collapsedFaceAreaThreshold. Small faces of shells that enclose volume
(slivers of a tessellation) are not judged by this rule.
*/
BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateNoCollapsedLaminae(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    double threshold = collapsedFaceAreaThreshold(numericContext);
    // C++ port note: an identity TreeMap stands for Java's IdentityHashMap
    TreeMap<_PolyhedralBoundedSolidFace*, int> shellOf;
    ArrayList<ArrayList<_PolyhedralBoundedSolidFace*>*> shells;
    BOOLEAN ok = TRUE;
    long int i;
    long int j;
    long int k;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* seedRef = solidRef->getPolygonsList().get(i);
        if ( shellOf.containsKey(seedRef) ) {
            continue;
        }
        /// OWN: handed to list `shells`.
        ArrayList<_PolyhedralBoundedSolidFace*>* shell =
            new ArrayList<_PolyhedralBoundedSolidFace*>();
        ArrayDeque<_PolyhedralBoundedSolidFace*> pending;
        shellOf.put(seedRef, (int)shells.size());
        pending.addLast(seedRef);
        while ( !pending.isEmpty() ) {
            /// BORROW: result of `ArrayDeque::pollFirst`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = pending.pollFirst();
            shell->add(faceRef);
            for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* loopRef =
                    faceRef->getBoundariesList().get(j);
                for ( k = 0; k < loopRef->getHalfEdgesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                    /// deleted here.
                    _PolyhedralBoundedSolidHalfEdge* heRef =
                        loopRef->getHalfEdgesList().get(k);
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid
                    /// in this function; never deleted here.
                    _PolyhedralBoundedSolidHalfEdge* mateRef = 0;
                    if ( heRef->getParentEdge() != 0 ) {
                        mateRef = heRef->mirrorHalfEdge();
                    }
                    if ( mateRef == 0 || mateRef->getParentLoop() == 0 ) {
                        continue;
                    }
                    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in
                    /// this function; never deleted here.
                    _PolyhedralBoundedSolidFace* otherRef =
                        mateRef->getParentLoop()->getParentFace();
                    if ( otherRef != 0 && !shellOf.containsKey(otherRef) ) {
                        shellOf.put(otherRef, (int)shells.size());
                        pending.addLast(otherRef);
                    }
                }
            }
        }
        shells.add(shell);
    }

    for ( i = 0; i < shells.size(); i++ ) {
        /// BORROW: element of `shells`; valid in this function; never deleted here.
        ArrayList<_PolyhedralBoundedSolidFace*>* shellRef = shells.get(i);
        if ( shellRef->size() != 2 ) {
            continue;
        }
        double area = faceArea(shellRef->get(0));
        if ( area < threshold ) {
            append(msgRef, "  - Lamina of faces [" + str(shellRef->get(0)->getId()) +
                "] and [" + str(shellRef->get(1)->getId()) + "] is collapsed: area " +
                Double::toString(area) + " < " + Double::toString(threshold) +
                ".\n");
            ok = FALSE;
        }
    }
    for ( i = 0; i < shells.size(); i++ ) {
        delete shells.get(i);
    }
    return ok;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateNoCoincidentVertices(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context,
    String* msgRef)
{
    long int i;
    long int j;
    BOOLEAN ok;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* viRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* vjRef;

    ok = TRUE;
    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        viRef = solidRef->getVerticesList().get(i);
        if ( viRef == 0 ) {
            continue;
        }
        for ( j = i + 1; j < solidRef->getVerticesList().size(); j++ ) {
            vjRef = solidRef->getVerticesList().get(j);
            if ( vjRef == 0 ) {
                continue;
            }
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                     viRef->getPosition(), vjRef->getPosition(), context) ) {
                /// OWN: deleted in this function.
                String* position = viRef->getPosition().toString();
                append(msgRef, "  coincident vertices: v" + str(viRef->getId()) +
                    " and v" + str(vjRef->getId()) + " at " + position->c_str() + "\n");
                delete position;
                ok = FALSE;
            }
        }
    }
    return ok;
}

BOOLEAN PolyhedralBoundedSolidGeometricValidator::validateUniqueFaceAndVertexIds(
    PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    BOOLEAN ok;
    long int i;
    long int j;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fiRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fjRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* viRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* vjRef;

    ok = TRUE;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        fiRef = solidRef->getPolygonsList().get(i);
        if ( fiRef == 0 ) {
            continue;
        }
        if ( fiRef->getId() > solidRef->getMaxFaceId() ) {
            append(msgRef, "  face id " + str(fiRef->getId()) + " exceeds maxFaceId=" +
                str(solidRef->getMaxFaceId()) + "\n");
            ok = FALSE;
        }
        for ( j = i + 1; j < solidRef->getPolygonsList().size(); j++ ) {
            fjRef = solidRef->getPolygonsList().get(j);
            if ( fjRef != 0 && fiRef->getId() == fjRef->getId() ) {
                append(msgRef, "  duplicate face id=" + str(fiRef->getId()) + "\n");
                ok = FALSE;
            }
        }
    }

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        viRef = solidRef->getVerticesList().get(i);
        if ( viRef == 0 ) {
            continue;
        }
        if ( viRef->getId() > solidRef->getMaxVertexId() ) {
            append(msgRef, "  vertex id " + str(viRef->getId()) + " exceeds maxVertexId=" +
                str(solidRef->getMaxVertexId()) + "\n");
            ok = FALSE;
        }
        for ( j = i + 1; j < solidRef->getVerticesList().size(); j++ ) {
            vjRef = solidRef->getVerticesList().get(j);
            if ( vjRef != 0 && viRef->getId() == vjRef->getId() ) {
                append(msgRef, "  duplicate vertex id=" + str(viRef->getId()) + "\n");
                ok = FALSE;
            }
        }
    }

    return ok;
}
