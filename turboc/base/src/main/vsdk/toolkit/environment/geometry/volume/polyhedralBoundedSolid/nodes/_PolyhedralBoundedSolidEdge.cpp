#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
static int pbs_edge_current_id = 1;

_PolyhedralBoundedSolidEdge::_PolyhedralBoundedSolidEdge()
    : rightHalfRef(0), leftHalfRef(0), id(pbs_edge_current_id++), debugColor(1,1,1)
{
}

int _PolyhedralBoundedSolidEdge::getEndingVertexId() const
{
    if ( leftHalfRef == 0 || leftHalfRef->getStartingVertex() == 0 ) return -1;
    return leftHalfRef->getStartingVertex()->getId();
}

int _PolyhedralBoundedSolidEdge::getStartingVertexId() const
{
    if ( rightHalfRef == 0 || rightHalfRef->getStartingVertex() == 0 ) return -1;
    return rightHalfRef->getStartingVertex()->getId();
}
