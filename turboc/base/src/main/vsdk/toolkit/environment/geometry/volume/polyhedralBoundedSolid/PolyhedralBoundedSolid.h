#ifndef __POLYHEDRAL_BOUNDED_SOLID__
#define __POLYHEDRAL_BOUNDED_SOLID__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"
// The node lists need the node classes complete (see CircularArrayList)
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
class Ray;
class RayHit;
class Vector3Dd;
class InfinitePlane;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidVertex;

class PolyhedralBoundedSolid : public Solid {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    enum {
        PLUS = 1,
        MINUS = 0
    };

private:
    /// OWN: elements deleted in the destructor; this solid is the table of its nodes.
    CircularArrayList<_PolyhedralBoundedSolidFace*> polygonsList;
    /// OWN: elements deleted in the destructor; this solid is the table of its nodes.
    CircularArrayList<_PolyhedralBoundedSolidEdge*> edgesList;
    /// OWN: elements deleted in the destructor; this solid is the table of its nodes.
    CircularArrayList<_PolyhedralBoundedSolidVertex*> verticesList;
    int maxVertexId;
    int maxFaceId;
    BOOLEAN modelIsValid;

    // C++ port: nodes unlinked by the Euler operators (see retire*). Java
    // leaves them to its garbage collector.
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    ArrayList<_PolyhedralBoundedSolidFace*> retiredFaces;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    ArrayList<_PolyhedralBoundedSolidLoop*> retiredLoops;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> retiredHalfEdges;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    ArrayList<_PolyhedralBoundedSolidEdge*> retiredEdges;
    /// OWN: elements deleted in `PolyhedralBoundedSolid::~PolyhedralBoundedSolid`.
    ArrayList<_PolyhedralBoundedSolidVertex*> retiredVertices;

    /// OWN: deleted in `PolyhedralBoundedSolid::clearVisibilityQueryCache`.
    InfinitePlane** queryPlaneCache;
    /// OWN: deleted in `PolyhedralBoundedSolid::clearVisibilityQueryCache`.
    double* queryFaceAabb;
    /// OWN: deleted in `PolyhedralBoundedSolid::clearVisibilityQueryCache`.
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext* queryNumericContext;
    int queryFaceCount;

    /// BORROW: `faceRef`: valid during the call; never deleted here.
    void computeFaceAabb(_PolyhedralBoundedSolidFace* faceRef, int index);
    BOOLEAN rayReachesFaceAabb(
        const Vector3Dd& origin,
        double dirX,
        double dirY,
        double dirZ,
        double maxT,
        int faceIndex,
        double pad);
    void clearVisibilityQueryCache();

public:
    PolyhedralBoundedSolid();
    virtual ~PolyhedralBoundedSolid();

    // C++ port: the Euler operators hand the nodes they unlink to these
    // methods instead of deleting them, since the callers may still read
    // them after the operator returns (Java leaves them to its garbage
    // collector). The solid deletes them when it is deleted. A retired face
    // or loop must not hold nodes anymore: its list is emptied here, without
    // deleting the elements.
    /// OWN: `face`: passes to `retiredFaces`; deleted in the destructor of the solid.
    void retireFace(_PolyhedralBoundedSolidFace* face);
    /// OWN: `loop`: passes to `retiredLoops`; deleted in the destructor of the solid.
    void retireLoop(_PolyhedralBoundedSolidLoop* loop);
    /// OWN: `he`: passes to `retiredHalfEdges`; deleted in the destructor of the solid.
    void retireHalfEdge(_PolyhedralBoundedSolidHalfEdge* he);
    /// OWN: `edge`: passes to `retiredEdges`; deleted in the destructor of the solid.
    void retireEdge(_PolyhedralBoundedSolidEdge* edge);
    /// OWN: `vertex`: passes to `retiredVertices`; deleted in the destructor of the solid.
    void retireVertex(_PolyhedralBoundedSolidVertex* vertex);
    /**
    C++ port: a boolean operation moves nodes between the copies of its
    operands and its result, and a node can stay listed in more than one of
    them for a while. This removes, from the lists of this solid (live and
    retired), every node that `referenceRef` lists (live or retired), so that
    each node has one owner.
    */
    /// BORROW: `referenceRef`: valid during the call; never deleted here.
    void unlistNodesOwnedBy(PolyhedralBoundedSolid* referenceRef);

    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* findFace(int id);
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* findVertex(int id);

    CircularArrayList<_PolyhedralBoundedSolidFace*>& getPolygonsList();
    void setPolygonsList(CircularArrayList<_PolyhedralBoundedSolidFace*>& polygonsList);
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& getEdgesList();
    void setEdgesList(CircularArrayList<_PolyhedralBoundedSolidEdge*>& edgesList);
    CircularArrayList<_PolyhedralBoundedSolidVertex*>& getVerticesList();
    void setVerticesList(CircularArrayList<_PolyhedralBoundedSolidVertex*>& verticesList);

    int getMaxVertexId() const;
    void setMaxVertexId(int maxVertexId);
    int getMaxFaceId() const;
    void setMaxFaceId(int maxFaceId);

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    BOOLEAN isValid() const;
    void setValidationState(BOOLEAN flag);

    /// BORROW: `otherRef`: valid during the call; never deleted here.
    void merge(PolyhedralBoundedSolid* otherRef);

    void beginVisibilityQueries();
    void endVisibilityQueries();
    BOOLEAN visibilityQueriesActive() const;
    /**
    The plane of a face: the one of the cache during visibility queries, or
    else `outStorage`, where the plane is computed.
    @return null when there is no such face or it has no plane
    */
    /// BORROW (return): plane of `queryPlaneCache` or address of `outStorage`; never deleted by the
    /// caller.
    InfinitePlane* cachedFacePlane(int faceIndex, InfinitePlane& outStorage);
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext queryToleranceContext();
    BOOLEAN queryRayReachesFace(
        const Vector3Dd& origin,
        double dirX,
        double dirY,
        double dirZ,
        double maxT,
        int faceIndex,
        double pad);
    BOOLEAN queryPointNearFace(
        const Vector3Dd& point,
        int faceIndex,
        double pad);

    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);
    virtual int computeQuantitativeInvisibility(const Vector3Dd& origin, const Vector3Dd& p);
    static int compareValue(double a, double b, double tolerance);
    void revert();

    /**
    @return a textual dump of the vertices, edges, faces and loops of the
    solid, as Java `toString`
    */
    String toString();

    /**
    A structural copy of this solid, as every other volume returns a new
    solid. A caller that only reads avoids the copy when it checks first if
    the geometry is a `PolyhedralBoundedSolid`.
    */
    /// OWN (return): new solid; the caller deletes it.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();
private:
    // Not copyable: declared and not defined
    PolyhedralBoundedSolid(const PolyhedralBoundedSolid&);
    PolyhedralBoundedSolid& operator=(const PolyhedralBoundedSolid&);
};

#endif
