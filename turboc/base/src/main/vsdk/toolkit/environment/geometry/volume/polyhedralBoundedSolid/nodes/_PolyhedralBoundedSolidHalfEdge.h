#ifndef __PLYHDRL_BNDD_SLD_HLF_EDG__
#define __PLYHDRL_BNDD_SLD_HLF_EDG__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
class _PolyhedralBoundedSolidLoop;
class _PolyhedralBoundedSolidEdge;
class _PolyhedralBoundedSolidVertex;

class _PolyhedralBoundedSolidHalfEdge : public ArrayLinkable {
private:
    /// ARENA: loop of the `boundariesList` of its face; deleted with the solid.
    _PolyhedralBoundedSolidLoop* parentLoopRef;
    /// ARENA: edge of the solid's `edgesList`; deleted with the solid.
    _PolyhedralBoundedSolidEdge* parentEdgeRef;
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* startingVertexRef;
    int id;

public:
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
    /// ARENA: `parentLoopRef`: loop of the `boundariesList` of its face; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge(_PolyhedralBoundedSolidVertex* vRef, _PolyhedralBoundedSolidLoop* parentLoopRef);

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* previous();
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* next();
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* mirrorHalfEdge();
    /// BORROW: `otherRef`: valid during the call; never deleted here.
    BOOLEAN vertexPositionMatch(_PolyhedralBoundedSolidHalfEdge* otherRef, double tolerance);

    /**
    @return a description of the node, as Java `toString`
    */
    String toString();

    /// ARENA (return): loop of the `boundariesList` of its face; deleted with the solid.
    _PolyhedralBoundedSolidLoop *getParentLoop() const { return parentLoopRef; }
    /// ARENA: `valueRef`: loop of the `boundariesList` of its face; deleted with the solid.
    void setParentLoop(_PolyhedralBoundedSolidLoop *valueRef) { parentLoopRef = valueRef; }
    /// ARENA (return): edge of the solid's `edgesList`; deleted with the solid.
    _PolyhedralBoundedSolidEdge *getParentEdge() const { return parentEdgeRef; }
    /// ARENA: `valueRef`: edge of the solid's `edgesList`; deleted with the solid.
    void setParentEdge(_PolyhedralBoundedSolidEdge *valueRef) { parentEdgeRef = valueRef; }
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex *getStartingVertex() const { return startingVertexRef; }
    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void setStartingVertex(_PolyhedralBoundedSolidVertex *valueRef) { startingVertexRef = valueRef; }
    int getId() const { return id; }
    void setId(int value) { id = value; }
};

#endif
