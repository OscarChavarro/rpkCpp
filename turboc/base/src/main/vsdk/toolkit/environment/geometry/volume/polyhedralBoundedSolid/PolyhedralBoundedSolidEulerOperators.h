#ifndef __PLYHDRL_BNDD_SLD_ELR_OPRTRS__
#define __PLYHDRL_BNDD_SLD_ELR_OPRTRS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidVertex;

class PolyhedralBoundedSolidEulerOperators {
public:
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    static void mvfs(PolyhedralBoundedSolid* solidRef, const Vector3Dd& pos, int vertexId, int faceId);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static void kvfs(PolyhedralBoundedSolid* solidRef);

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the `halfEdgesList` of its loop; deleted with the
    /// solid.
    static void lmev(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* he1Ref, _PolyhedralBoundedSolidHalfEdge* he2Ref, int vertexId, const Vector3Dd& p);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `he1Ref`: half-edge of the solid; retired here, it can be read until the solid is
    /// deleted.
    /// ARENA: `he2Ref`: half-edge of the solid; retired here unless it stays in its loop; deleted
    /// with the solid.
    static void lkev(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* he1Ref, _PolyhedralBoundedSolidHalfEdge* he2Ref);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the solid; retired here, it can be read until the
    /// solid is deleted.
    static void lkef(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* he1Ref, _PolyhedralBoundedSolidHalfEdge* he2Ref);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the `halfEdgesList` of its loop; deleted with the
    /// solid.
    /// ARENA (return): new face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* lmef(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* he1Ref, _PolyhedralBoundedSolidHalfEdge* he2Ref, int newFaceId);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `he1Ref`, `he2Ref`: half-edge of the solid; retired here unless it stays in its loop;
    /// deleted with the solid.
    static BOOLEAN lkemr(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* he1Ref, _PolyhedralBoundedSolidHalfEdge* he2Ref);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `face1Ref`: face of the solid's `polygonsList`; deleted with the solid.
    /// ARENA: `face2Ref`: face of the solid; retired here, it can be read until the solid is
    /// deleted.
    static BOOLEAN lkfmrh(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* face1Ref, _PolyhedralBoundedSolidFace* face2Ref);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `lRef`: loop of the `boundariesList` of its face; deleted with the solid.
    /// ARENA (return): new face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* lmfkrh(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidLoop* lRef, int newFaceId);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `face1Ref`: face of the solid's `polygonsList`; deleted with the solid.
    /// ARENA: `face2Ref`: face of the solid; retired here, it can be read until the solid is
    /// deleted.
    static void lkimrh(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* face1Ref, _PolyhedralBoundedSolidFace* face2Ref);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `lRef`: loop of the `boundariesList` of its face; deleted with the solid.
    /// ARENA (return): new face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* lmikrh(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidLoop* lRef, int newFaceId);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `he1Ref`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    /// ARENA: `he2Ref`: half-edge of the solid; retired here unless it stays in its loop; deleted
    /// with the solid.
    static void lmekr(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* he1Ref, _PolyhedralBoundedSolidHalfEdge* he2Ref);

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// ARENA: `lRef`: loop of the `boundariesList` of its face; deleted with the solid.
    /// ARENA: `toFaceRef`: face of the solid's `polygonsList`; deleted with the solid.
    static BOOLEAN lringmv(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidLoop* lRef, _PolyhedralBoundedSolidFace* toFaceRef, BOOLEAN setAsOuterLoop);

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN smev(PolyhedralBoundedSolid* solidRef, int f1, int v1, int v4, const Vector3Dd& p);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN mev(PolyhedralBoundedSolid* solidRef, int f1, int f2, int v1, int v2, int v3, int v4, const Vector3Dd& p);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    static BOOLEAN smef(PolyhedralBoundedSolid* solidRef, int f1, int v1, int v3, int newFaceId);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    static BOOLEAN mef(PolyhedralBoundedSolid* solidRef, int f1, int f2, int v1, int v2, int v3, int v4, int newFaceId);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN kemr(PolyhedralBoundedSolid* solidRef, int f1, int f2, int v1, int v2, int v3, int v4);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN kfmrh(PolyhedralBoundedSolid* solidRef, int f1, int f2);

private:
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `heRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    /// ARENA (return): new face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* lmefCircularFace(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidHalfEdge* heRef, int newFaceId);
};

#endif
