#include <float.h>
#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"

#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/processing/ComputationalGeometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/Math.h"

/// BORROW: string constant; never deleted.
static const char* const SOLID_WITH_MESSAGE = "Solid with ";

static Vector3Dd dropCoordinate(const Vector3Dd& in, int coordinate)
{
    switch ( coordinate ) {
      case 1:
        return Vector3Dd(in.y(), in.z(), 0);
      case 2:
        return Vector3Dd(in.x(), in.z(), 0);
      default:
        return Vector3Dd(in.x(), in.y(), 0);
    }
}

/// BORROW: `planeRef`: valid during the call; never deleted here.
static int dominantCoordinateForPlane(const InfinitePlane* planeRef)
{
    Vector3Dd n = planeRef->getNormal();

    if ( fabs(n.x()) >= fabs(n.y()) &&
         fabs(n.x()) >= fabs(n.z()) ) {
        return 1;
    }
    if ( fabs(n.y()) >= fabs(n.x()) &&
         fabs(n.y()) >= fabs(n.z()) ) {
        return 2;
    }
    return 3;
}

/**
Point in face test used by ray intersection: each loop is classified with
`Polygon2D::isPointInsideContour` in the dominant projection plane,
and the point is inside when it is inside an odd number of loops.
@param faceRef face to test
@param planeRef containing plane of `faceRef`
@param point point over the containing plane
@param tolerance distance under which the point is at the face border
@return Geometry::INSIDE, Geometry::LIMIT or Geometry::OUTSIDE
*/
/// BORROW: `faceRef`, `planeRef`: valid during the call; never deleted here.
static int testPointInsideForRayIntersection(
    _PolyhedralBoundedSolidFace* faceRef,
    const InfinitePlane* planeRef,
    const Vector3Dd& point,
    double tolerance)
{
    int dominantCoordinate;
    int insideLoopCount;
    long int i;
    Vector3Dd projectedPoint;

    if ( faceRef == 0 || planeRef == 0 ) {
        return Geometry::OUTSIDE;
    }

    dominantCoordinate = dominantCoordinateForPlane(planeRef);
    projectedPoint = dropCoordinate(point, dominantCoordinate);
    Vertex2D projectedPoint2D(projectedPoint.x(), projectedPoint.y());
    insideLoopCount = 0;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        ArrayList<Vertex2D> projectedLoopVertices;
        signed char loopStatus;

        if ( heRef == 0 ) {
            return Geometry::OUTSIDE;
        }
        startRef = heRef;

        do {
            if ( point.subtract(heRef->getStartingVertex()->getPosition()).length()
                 < 2 * tolerance ) {
                return Geometry::LIMIT;
            }
            if ( ComputationalGeometry::lineSegmentContainmentTest(
                     heRef->getStartingVertex()->getPosition(),
                     heRef->next()->getStartingVertex()->getPosition(),
                     point, tolerance) == Geometry::LIMIT ) {
                return Geometry::LIMIT;
            }

            projectedPoint = dropCoordinate(heRef->getStartingVertex()->getPosition(),
                dominantCoordinate);
            projectedLoopVertices.add(
                Vertex2D(projectedPoint.x(), projectedPoint.y()));
            heRef = heRef->next();
        } while ( heRef != startRef );

        loopStatus = Polygon2D::isPointInsideContour(
            projectedPoint2D, projectedLoopVertices);
        if ( loopStatus == 0 ) {
            return Geometry::LIMIT;
        }
        if ( loopStatus > 0 ) {
            insideLoopCount++;
        }
    }

    return ((insideLoopCount % 2) == 1) ?
        Geometry::INSIDE : Geometry::OUTSIDE;
}

static String intPreSpaces(int val, int fieldSize)
{
    String cad = Cpp98Support::toString(val);
    String sb;
    int remain = fieldSize - (int)cad.length();

    for ( ; remain > 0; remain-- ) {
        sb += " ";
    }
    sb += cad;
    return String(sb.c_str());
}


PolyhedralBoundedSolid::PolyhedralBoundedSolid()
    : maxVertexId(-1),
      maxFaceId(-1),
      modelIsValid(FALSE),
      queryPlaneCache(0),
      queryFaceAabb(0),
      queryNumericContext(0),
      queryFaceCount(0)
{
}

PolyhedralBoundedSolid::~PolyhedralBoundedSolid()
{
    clearVisibilityQueryCache();
    long int i;
    for (i = 0; i < polygonsList.size(); ++i) delete polygonsList.get(i);
    for (i = 0; i < edgesList.size(); ++i) delete edgesList.get(i);
    for (i = 0; i < verticesList.size(); ++i) delete verticesList.get(i);
    for (i = 0; i < retiredFaces.size(); ++i) delete retiredFaces.get(i);
    for (i = 0; i < retiredLoops.size(); ++i) delete retiredLoops.get(i);
    for (i = 0; i < retiredHalfEdges.size(); ++i) delete retiredHalfEdges.get(i);
    for (i = 0; i < retiredEdges.size(); ++i) delete retiredEdges.get(i);
    for (i = 0; i < retiredVertices.size(); ++i) delete retiredVertices.get(i);
}

void PolyhedralBoundedSolid::retireFace(_PolyhedralBoundedSolidFace* face)
{
    if ( face == NULL ) return;
    face->getBoundariesList().clear();
    retiredFaces.add(face);
}

void PolyhedralBoundedSolid::retireLoop(_PolyhedralBoundedSolidLoop* loop)
{
    if ( loop == NULL ) return;
    loop->getHalfEdgesList().clear();
    retiredLoops.add(loop);
}

void PolyhedralBoundedSolid::retireHalfEdge(_PolyhedralBoundedSolidHalfEdge* he)
{
    if ( he == NULL ) return;
    retiredHalfEdges.add(he);
}

void PolyhedralBoundedSolid::retireEdge(_PolyhedralBoundedSolidEdge* edge)
{
    if ( edge == NULL ) return;
    retiredEdges.add(edge);
}

void PolyhedralBoundedSolid::retireVertex(_PolyhedralBoundedSolidVertex* vertex)
{
    if ( vertex == NULL ) return;
    retiredVertices.add(vertex);
}

/*
C++ port note: overloads per node type instead of function templates. Turbo
C++ 3.0 rejects `static` function templates and cannot deduce `T` from an
argument such as `CircularArrayList<T*>&`.
*/
#define VSDK_RETIRED_NODE_HELPERS(T) \
static void removeOwnedFromRetired(ArrayList<T*>& list, TreeSet<T*>& set) \
{ \
    long int i = 0; \
    while ( i < list.size() ) { \
        if ( set.contains(list.get(i)) ) list.remove(i); \
        else i++; \
    } \
}

#define VSDK_LISTED_NODE_HELPERS(T) \
VSDK_RETIRED_NODE_HELPERS(T) \
static void collectOwnedNodes(TreeSet<T*>& set, CircularArrayList<T*>& live, \
    ArrayList<T*>& retired) \
{ \
    long int i; \
    for ( i = 0; i < live.size(); i++ ) set.add(live.get(i)); \
    for ( i = 0; i < retired.size(); i++ ) set.add(retired.get(i)); \
} \
static void removeOwnedFromLive(CircularArrayList<T*>& list, TreeSet<T*>& set) \
{ \
    long int i = 0; \
    while ( i < list.size() ) { \
        if ( set.contains(list.get(i)) ) list.remove(i); \
        else i++; \
    } \
}

VSDK_LISTED_NODE_HELPERS(_PolyhedralBoundedSolidFace)
VSDK_LISTED_NODE_HELPERS(_PolyhedralBoundedSolidEdge)
VSDK_LISTED_NODE_HELPERS(_PolyhedralBoundedSolidVertex)
VSDK_RETIRED_NODE_HELPERS(_PolyhedralBoundedSolidLoop)
VSDK_RETIRED_NODE_HELPERS(_PolyhedralBoundedSolidHalfEdge)

void PolyhedralBoundedSolid::unlistNodesOwnedBy(PolyhedralBoundedSolid* referenceRef)
{
    if ( referenceRef == NULL || referenceRef == this ) return;
    TreeSet<_PolyhedralBoundedSolidFace*> faces;
    TreeSet<_PolyhedralBoundedSolidEdge*> edges;
    TreeSet<_PolyhedralBoundedSolidVertex*> vertices;
    TreeSet<_PolyhedralBoundedSolidLoop*> loops;
    TreeSet<_PolyhedralBoundedSolidHalfEdge*> halfEdges;
    long int i;

    collectOwnedNodes(faces, referenceRef->polygonsList, referenceRef->retiredFaces);
    collectOwnedNodes(edges, referenceRef->edgesList, referenceRef->retiredEdges);
    collectOwnedNodes(vertices, referenceRef->verticesList, referenceRef->retiredVertices);
    for ( i = 0; i < referenceRef->retiredLoops.size(); i++ ) {
        loops.add(referenceRef->retiredLoops.get(i));
    }
    for ( i = 0; i < referenceRef->retiredHalfEdges.size(); i++ ) {
        halfEdges.add(referenceRef->retiredHalfEdges.get(i));
    }
    removeOwnedFromLive(polygonsList, faces);
    removeOwnedFromLive(edgesList, edges);
    removeOwnedFromLive(verticesList, vertices);
    removeOwnedFromRetired(retiredFaces, faces);
    removeOwnedFromRetired(retiredEdges, edges);
    removeOwnedFromRetired(retiredVertices, vertices);
    removeOwnedFromRetired(retiredLoops, loops);
    removeOwnedFromRetired(retiredHalfEdges, halfEdges);
}

_PolyhedralBoundedSolidFace* PolyhedralBoundedSolid::findFace(int id)
{
    for (long int i = 0; i < polygonsList.size(); ++i) {
        if (polygonsList.get(i) != 0 && polygonsList.get(i)->getId() == id) {
            return polygonsList.get(i);
        }
    }
    return 0;
}

_PolyhedralBoundedSolidVertex* PolyhedralBoundedSolid::findVertex(int id)
{
    for (long int i = 0; i < verticesList.size(); ++i) {
        if (verticesList.get(i) != 0 && verticesList.get(i)->getId() == id) {
            return verticesList.get(i);
        }
    }
    return 0;
}

CircularArrayList<_PolyhedralBoundedSolidFace*>&
PolyhedralBoundedSolid::getPolygonsList()
{
    return polygonsList;
}

void PolyhedralBoundedSolid::setPolygonsList(
    CircularArrayList<_PolyhedralBoundedSolidFace*>& v)
{
    polygonsList.clear();
    for (long int i = 0; i < v.size(); ++i) {
        polygonsList.add(v.get(i));
    }
}

CircularArrayList<_PolyhedralBoundedSolidEdge*>&
PolyhedralBoundedSolid::getEdgesList()
{
    return edgesList;
}

void PolyhedralBoundedSolid::setEdgesList(
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& v)
{
    edgesList.clear();
    for (long int i = 0; i < v.size(); ++i) {
        edgesList.add(v.get(i));
    }
}

CircularArrayList<_PolyhedralBoundedSolidVertex*>&
PolyhedralBoundedSolid::getVerticesList()
{
    return verticesList;
}

void PolyhedralBoundedSolid::setVerticesList(
    CircularArrayList<_PolyhedralBoundedSolidVertex*>& v)
{
    verticesList.clear();
    for (long int i = 0; i < v.size(); ++i) {
        verticesList.add(v.get(i));
    }
}

int PolyhedralBoundedSolid::getMaxVertexId() const { return maxVertexId; }
void PolyhedralBoundedSolid::setMaxVertexId(int v) { maxVertexId = v; }
int PolyhedralBoundedSolid::getMaxFaceId() const { return maxFaceId; }
void PolyhedralBoundedSolid::setMaxFaceId(int v) { maxFaceId = v; }

Ray* PolyhedralBoundedSolid::doIntersectionFirstHit(const Ray& inOutRay) const
{
    RayHit hit(RayHit::DETAIL_NONE, TRUE);
    if (doIntersectionFirstHit(inOutRay, &hit) && hit.getRay() != 0) {
        return new Ray(*hit.getRay());
    }
    return 0;
}

BOOLEAN PolyhedralBoundedSolid::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    double minT = DBL_MAX;
    RayHit bestInfo;
    BOOLEAN found = FALSE;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(this);

    for (long int i = 0; i < polygonsList.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = polygonsList.get(i);
        if (faceRef == 0) {
            continue;
        }

        /// OWN: deleted in this function.
        InfinitePlane* containingPlane = faceRef->getContainingPlane();
        if (containingPlane == 0) {
            continue;
        }

        RayHit planeHit;
        BOOLEAN hitsPlane = containingPlane->doIntersectionFirstHit(inRay, &planeHit);
        if (hitsPlane && planeHit.getRay() != 0 && planeHit.getRay()->getT() < minT) {
            Ray hit = *(planeHit.getRay());
            hit = hit.withDirection(hit.getDirection().normalized());
            Vector3Dd p = hit.getOrigin().add(hit.getDirection().multiply(hit.getT()));
            int pos = testPointInsideForRayIntersection(
                faceRef, containingPlane, p, numericContext.bigEpsilon());
            if (pos == Geometry::INSIDE || pos == Geometry::LIMIT) {
                minT = hit.getT();
                bestInfo = planeHit;
                found = TRUE;
            }
        }

        delete containingPlane;
    }

    if (!found) {
        return FALSE;
    }

    if (outHitRef != 0) {
        outHitRef->clone(bestInfo);
        outHitRef->setRay(inRay.withT(minT));
    }
    return TRUE;
}

void PolyhedralBoundedSolid::doExtraInformation(
    const Ray& inRay,
    double inT,
    RayHit* outDataRef) const
{
    if (outDataRef == 0) {
        return;
    }
    doIntersectionFirstHit(inRay.withT(inT), outDataRef);
}

double* PolyhedralBoundedSolid::getMinMax() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    double minX = DBL_MAX;
    double minY = DBL_MAX;
    double minZ = DBL_MAX;
    double maxX = -DBL_MAX;
    double maxY = -DBL_MAX;
    double maxZ = -DBL_MAX;

    for (long int i = 0; i < verticesList.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = verticesList.get(i);
        if (vRef == 0) {
            continue;
        }
        double x = vRef->getPosition().x();
        double y = vRef->getPosition().y();
        double z = vRef->getPosition().z();

        if ( x < minX ) minX = x;
        if ( y < minY ) minY = y;
        if ( z < minZ ) minZ = z;
        if ( x > maxX ) maxX = x;
        if ( y > maxY ) maxY = y;
        if ( z > maxZ ) maxZ = z;
    }

    minMax[0] = minX;
    minMax[1] = minY;
    minMax[2] = minZ;
    minMax[3] = maxX;
    minMax[4] = maxY;
    minMax[5] = maxZ;
    return minMax;
}

BOOLEAN PolyhedralBoundedSolid::isValid() const { return modelIsValid; }
void PolyhedralBoundedSolid::setValidationState(BOOLEAN flag) { modelIsValid = flag; }

void PolyhedralBoundedSolid::merge(PolyhedralBoundedSolid* otherRef)
{
    if (otherRef == 0) return;
    int offsetFacesId = getMaxFaceId();
    int offsetVertexId = getMaxVertexId();

    while (otherRef->getPolygonsList().size() != 0) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = otherRef->getPolygonsList().get(0);
        fRef->setId(fRef->getId() + offsetFacesId);
        // The merged face now belongs to this solid: Euler operators
        // (i.e. `lkfmrh` when gluing) check `parentSolid`
        fRef->setParentSolid(this);
        if (fRef->getId() > maxFaceId) maxFaceId = fRef->getId();
        polygonsList.add(fRef);
        otherRef->getPolygonsList().remove(0L);
    }
    while (otherRef->getEdgesList().size() != 0) {
        edgesList.add(otherRef->getEdgesList().get(0));
        otherRef->getEdgesList().remove(0L);
    }
    while (otherRef->getVerticesList().size() != 0) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = otherRef->getVerticesList().get(0);
        vRef->setId(vRef->getId() + offsetVertexId);
        if (vRef->getId() > maxVertexId) maxVertexId = vRef->getId();
        verticesList.add(vRef);
        otherRef->getVerticesList().remove(0L);
    }
}

void PolyhedralBoundedSolid::computeFaceAabb(
    _PolyhedralBoundedSolidFace* faceRef,
    int index)
{
    double minX = DBL_MAX;
    double minY = DBL_MAX;
    double minZ = DBL_MAX;
    double maxX = -DBL_MAX;
    double maxY = -DBL_MAX;
    double maxZ = -DBL_MAX;

    if (faceRef != 0) {
        for (long int b = 0; b < faceRef->getBoundariesList().size(); ++b) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(b);
            if (loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0) {
                continue;
            }

            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
            do {
                if (heRef->getStartingVertex() != 0) {
                    Vector3Dd q = heRef->getStartingVertex()->getPosition();
                    minX = Math::min(minX, q.x());
                    minY = Math::min(minY, q.y());
                    minZ = Math::min(minZ, q.z());
                    maxX = Math::max(maxX, q.x());
                    maxY = Math::max(maxY, q.y());
                    maxZ = Math::max(maxZ, q.z());
                }
                heRef = heRef->next();
            } while (heRef != 0 && heRef != startRef);
        }
    }

    if (minX == DBL_MAX) {
        minX = minY = minZ = maxX = maxY = maxZ = 0.0;
    }

    int o = index * 6;
    queryFaceAabb[o] = minX;
    queryFaceAabb[o + 1] = minY;
    queryFaceAabb[o + 2] = minZ;
    queryFaceAabb[o + 3] = maxX;
    queryFaceAabb[o + 4] = maxY;
    queryFaceAabb[o + 5] = maxZ;
}

BOOLEAN PolyhedralBoundedSolid::rayReachesFaceAabb(
    const Vector3Dd& origin,
    double dirX,
    double dirY,
    double dirZ,
    double maxT,
    int faceIndex,
    double pad)
{
    int o = faceIndex * 6;
    double tMin = 0.0;
    double tMax = maxT;

    if (Cpp98Support::abs(dirX) < 1.0e-12) {
        if (origin.x() < queryFaceAabb[o] - pad ||
            origin.x() > queryFaceAabb[o + 3] + pad) {
            return FALSE;
        }
    }
    else {
        double t1 = (queryFaceAabb[o] - pad - origin.x()) / dirX;
        double t2 = (queryFaceAabb[o + 3] + pad - origin.x()) / dirX;
        if (t1 > t2) { double t = t1; t1 = t2; t2 = t; }
        if (t1 > tMin) tMin = t1;
        if (t2 < tMax) tMax = t2;
        if (tMin > tMax) return FALSE;
    }

    if (Cpp98Support::abs(dirY) < 1.0e-12) {
        if (origin.y() < queryFaceAabb[o + 1] - pad ||
            origin.y() > queryFaceAabb[o + 4] + pad) {
            return FALSE;
        }
    }
    else {
        double t1 = (queryFaceAabb[o + 1] - pad - origin.y()) / dirY;
        double t2 = (queryFaceAabb[o + 4] + pad - origin.y()) / dirY;
        if (t1 > t2) { double t = t1; t1 = t2; t2 = t; }
        if (t1 > tMin) tMin = t1;
        if (t2 < tMax) tMax = t2;
        if (tMin > tMax) return FALSE;
    }

    if (Cpp98Support::abs(dirZ) < 1.0e-12) {
        if (origin.z() < queryFaceAabb[o + 2] - pad ||
            origin.z() > queryFaceAabb[o + 5] + pad) {
            return FALSE;
        }
    }
    else {
        double t1 = (queryFaceAabb[o + 2] - pad - origin.z()) / dirZ;
        double t2 = (queryFaceAabb[o + 5] + pad - origin.z()) / dirZ;
        if (t1 > t2) { double t = t1; t1 = t2; t2 = t; }
        if (t1 > tMin) tMin = t1;
        if (t2 < tMax) tMax = t2;
        if (tMin > tMax) return FALSE;
    }

    return TRUE;
}

void PolyhedralBoundedSolid::clearVisibilityQueryCache()
{
    if (queryPlaneCache != 0) {
        for (int i = 0; i < queryFaceCount; ++i) {
            delete queryPlaneCache[i];
        }
        delete[] queryPlaneCache;
        queryPlaneCache = 0;
    }
    delete[] queryFaceAabb;
    queryFaceAabb = 0;
    delete queryNumericContext;
    queryNumericContext = 0;
    queryFaceCount = 0;
}

void PolyhedralBoundedSolid::beginVisibilityQueries()
{
    clearVisibilityQueryCache();

    queryNumericContext = new PolyhedralBoundedSolidNumericPolicy::ToleranceContext(
        PolyhedralBoundedSolidNumericPolicy::forSolid(this));
    queryFaceCount = ((int)(polygonsList.size()));
    queryPlaneCache = new InfinitePlane*[queryFaceCount];
    queryFaceAabb = new double[queryFaceCount * 6];

    for (int i = 0; i < queryFaceCount; ++i) {
        queryPlaneCache[i] = 0;
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = polygonsList.get(i);
        if (faceRef != 0) {
            queryPlaneCache[i] = faceRef->getContainingPlane();
        }
        computeFaceAabb(faceRef, i);
    }
}

void PolyhedralBoundedSolid::endVisibilityQueries()
{
    clearVisibilityQueryCache();
}

BOOLEAN PolyhedralBoundedSolid::visibilityQueriesActive() const
{
    return queryPlaneCache != 0;
}

InfinitePlane* PolyhedralBoundedSolid::cachedFacePlane(int faceIndex,
    InfinitePlane& outStorage)
{
    if (queryPlaneCache != 0 &&
        faceIndex >= 0 &&
        faceIndex < queryFaceCount) {
        return queryPlaneCache[faceIndex];
    }
    if (faceIndex < 0 || faceIndex >= polygonsList.size()) {
        return 0;
    }
    /// OWN: deleted in this function; may be null.
    InfinitePlane* plane = polygonsList.get(faceIndex)->getContainingPlane();
    if (plane == 0) {
        return 0;
    }
    outStorage = *plane;
    delete plane;
    return &outStorage;
}

PolyhedralBoundedSolidNumericPolicy::ToleranceContext
PolyhedralBoundedSolid::queryToleranceContext()
{
    if (queryNumericContext != 0) {
        return *queryNumericContext;
    }
    return PolyhedralBoundedSolidNumericPolicy::forSolid(this);
}

BOOLEAN PolyhedralBoundedSolid::queryRayReachesFace(
    const Vector3Dd& origin,
    double dirX,
    double dirY,
    double dirZ,
    double maxT,
    int faceIndex,
    double pad)
{
    if (queryFaceAabb == 0) {
        return TRUE;
    }
    return rayReachesFaceAabb(
        origin, dirX, dirY, dirZ, maxT, faceIndex, pad);
}

BOOLEAN PolyhedralBoundedSolid::queryPointNearFace(
    const Vector3Dd& point,
    int faceIndex,
    double pad)
{
    if (queryFaceAabb == 0) {
        return TRUE;
    }
    int o = faceIndex * 6;
    return point.x() >= queryFaceAabb[o] - pad &&
        point.x() <= queryFaceAabb[o + 3] + pad &&
        point.y() >= queryFaceAabb[o + 1] - pad &&
        point.y() <= queryFaceAabb[o + 4] + pad &&
        point.z() >= queryFaceAabb[o + 2] - pad &&
        point.z() <= queryFaceAabb[o + 5] + pad;
}

/**
Check the general interface contract in superclass method
Geometry.doContainmentTest. Delegated to the robust predicate layer
(`PolyhedralBoundedSolidPredicates::classifyPoint`): a point on a face is
`LIMIT`, any other is classified by a ray-cast parity test.

C++ port note: the point is a reference, so the Java check for a null
point is not needed.
@param p point to classify, in the space of the solid
@param distanceTolerance distance to the faces under which the point is
classified as `LIMIT`
@return INSIDE, OUTSIDE or LIMIT constant value
*/
int PolyhedralBoundedSolid::doContainmentTest(const Vector3Dd& p,
                                              double distanceTolerance)
{
    return PolyhedralBoundedSolidPredicates::classifyPoint(this, p,
        distanceTolerance);
}

int PolyhedralBoundedSolid::computeQuantitativeInvisibility(
    const Vector3Dd& origin,
    const Vector3Dd& p)
{
    return PolyhedralBoundedSolidPredicates::quantitativeInvisibility(
        this, origin, p);
}

int PolyhedralBoundedSolid::compareValue(double a, double b, double tolerance)
{
    double delta = Cpp98Support::abs(a - b);
    if (delta < tolerance) return 0;
    return (a > b) ? 1 : -1;
}

void PolyhedralBoundedSolid::revert()
{
    for (long int i = 0; i < polygonsList.size(); ++i) {
        if (polygonsList.get(i) != 0) {
            polygonsList.get(i)->revert();
        }
    }
}

String PolyhedralBoundedSolid::toString()
{
    StringBuilder msg;
    long int i;
    long int j;

    msg.append("= POLYHEDRAL BOUNDED SOLID STRUCTURE ==========================================\n");
    msg.append(SOLID_WITH_MESSAGE).append(verticesList.size()).append(" vertices:\n");
    for ( i = 0; i < verticesList.size(); i++ ) {
        msg.append("  - ").append(verticesList.get(i)->toString().c_str()).append("\n");
    }

    msg.append(SOLID_WITH_MESSAGE).append(edgesList.size()).append(" edges:\n");
    for ( i = 0; i < edgesList.size(); i++ ) {
        msg.append("  - ").append(edgesList.get(i)->toString().c_str()).append("\n");
    }
    msg.append(SOLID_WITH_MESSAGE).append(polygonsList.size()).append(" faces:\n");

    for ( i = 0; i < polygonsList.size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = polygonsList.get(i);
        msg.append("  - ").append(faceRef->toString().c_str()).append("\n");
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef;
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef;
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heStartRef;

            msg.append("    . Loop ").append(j).append(", with half-edges: \n");
            loopRef = faceRef->getBoundariesList().get(j);

            msg.append("      | HeID  | StartVertex | End Vertex | nccw He | pccw He | parentEdge | mirror He | neighbor face\n");
            msg.append("      +-------+-------------+------------+---------+---------+------------+-----------+-------------+\n");

            heRef = loopRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                msg.append("<Loop without starting half-edge!>\n");
                continue;
            }
            heStartRef = heRef;
            do {
                heRef = heRef->next();
                if ( heRef == 0 ) {
                    // Loop is not closed!
                    msg.append("      |  - (not closed loop)\n");
                    break;
                }

                msg.append("      | ")
                    .append(intPreSpaces(heRef->getId(), 4).c_str())
                    .append(((heRef == loopRef->getBoundaryStartHalfEdge()) ? "*" : " "))
                    .append(" | ")
                    .append(intPreSpaces(heRef->getStartingVertex()->getId(), 11).c_str())
                    .append(" | ")
                    .append(intPreSpaces(heRef->next()->getStartingVertex()->getId(), 10).c_str())
                    .append(" | ")
                    .append(intPreSpaces(heRef->next()->getId(), 7).c_str())
                    .append(" | ")
                    .append(intPreSpaces(heRef->previous()->getId(), 7).c_str())
                    .append(" | ");
                if ( heRef->getParentEdge() != 0 ) {
                    msg.append(intPreSpaces(heRef->getParentEdge()->getId(), 10).c_str());
                }
                else {
                    msg.append("    <null>");
                }
                msg.append(" | ");
                if ( heRef->mirrorHalfEdge() != 0 ) {
                    msg.append(intPreSpaces(heRef->mirrorHalfEdge()->getId(), 9).c_str())
                        .append(" | ")
                        .append(intPreSpaces(heRef->mirrorHalfEdge()->getParentLoop()->getParentFace()->getId(), 11).c_str())
                        .append(" | ");
                }
                else {
                    msg.append(" No Mirror Half Edge!   | ");
                }

                msg.append("\n");

            } while ( heRef != heStartRef );
        }
    }
    msg.append("= END OF POLYHEDRAL BOUNDED SOLID STRUCTURE ===================================\n");
    return msg.toString();
}

PolyhedralBoundedSolid* PolyhedralBoundedSolid::exportToPolyhedralBoundedSolid()
{
    return PolyhedralBoundedSolidStructuralCopy::copy(this);
}

const Class PolyhedralBoundedSolid::CLASS = { "PolyhedralBoundedSolid", &Solid::CLASS };

const Class *
PolyhedralBoundedSolid::getClass() const
{
    return &CLASS;
}
