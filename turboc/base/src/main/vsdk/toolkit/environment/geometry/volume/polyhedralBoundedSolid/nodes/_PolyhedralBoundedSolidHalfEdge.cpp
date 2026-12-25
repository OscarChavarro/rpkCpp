#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
static int pbs_half_edge_current_id = 1;

_PolyhedralBoundedSolidHalfEdge::_PolyhedralBoundedSolidHalfEdge(_PolyhedralBoundedSolidVertex* vRef, _PolyhedralBoundedSolidLoop* inParentLoopRef)
    : parentLoopRef(inParentLoopRef), parentEdgeRef(0), startingVertexRef(vRef), id(pbs_half_edge_current_id++)
{
}

_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidHalfEdge::previous()
{
    return (parentLoopRef != 0) ? parentLoopRef->getHalfEdgesList().previousOf(this) : 0;
}

_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidHalfEdge::next()
{
    return (parentLoopRef != 0) ? parentLoopRef->getHalfEdgesList().nextOf(this) : 0;
}

_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge()
{
    if ( parentEdgeRef == 0 ) return 0;
    if ( this == parentEdgeRef->getRightHalf() ) return parentEdgeRef->getLeftHalf();
    return parentEdgeRef->getRightHalf();
}

BOOLEAN _PolyhedralBoundedSolidHalfEdge::vertexPositionMatch(_PolyhedralBoundedSolidHalfEdge* otherRef, double tolerance)
{
    if ( otherRef == 0 || startingVertexRef == 0 || otherRef->startingVertexRef == 0 ) return FALSE;
    return startingVertexRef->getPosition().subtract(otherRef->startingVertexRef->getPosition()).length() <= tolerance;
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
