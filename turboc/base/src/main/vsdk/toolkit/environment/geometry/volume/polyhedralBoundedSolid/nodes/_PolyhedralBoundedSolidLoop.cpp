
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
_PolyhedralBoundedSolidLoop::_PolyhedralBoundedSolidLoop(_PolyhedralBoundedSolidFace* parentRef)
    : parentFaceRef(parentRef), boundaryStartHalfEdgeRef(0)
{
    if ( parentFaceRef != 0 ) {
        parentFaceRef->getBoundariesList().add(this);
    }
}

_PolyhedralBoundedSolidLoop::~_PolyhedralBoundedSolidLoop()
{
    for (long int i = 0; i < halfEdgesList.size(); ++i) {
        if (halfEdgesList.get(i) != 0) {
            delete halfEdgesList.get(i);
        }
    }
}

void _PolyhedralBoundedSolidLoop::unlistHalfEdge(_PolyhedralBoundedSolidHalfEdge* heRef)
{
    if ( halfEdgesList.locateWindowAtElem(heRef) ) {
        halfEdgesList.removeElemAtWindow();
    }
    boundaryStartHalfEdgeRef = halfEdgesList.size() == 0 ? 0 : halfEdgesList.get(0);
}

/**
Locates a half edge that goes from vertex with id `a` to vertex with id `b`,
traversing the loop from its boundary start half edge.
@param a starting vertex id
@param b ending vertex id
@return requested halfedge, or null if no such half edge exists in this loop
*/
_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidLoop::halfEdgeVertices(int a, int b)
{
    /// BORROW: `boundaryStartHalfEdgeRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid
    /// in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: `heRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* oldheRef;

    heRef = boundaryStartHalfEdgeRef;
    if ( heRef == 0 ) {
        return 0;
    }
    do {
        oldheRef = heRef;
        heRef = heRef->next();
        if ( heRef == 0 ) {
            // Loop is not closed!
            break;
        }

        if ( oldheRef->getStartingVertex()->getId() == a && heRef->getStartingVertex()->getId() == b ) {
            return oldheRef;
        }

    } while ( heRef != boundaryStartHalfEdgeRef );
    return 0;
}

/**
Locates the first half edge starting at vertex with id `a`, traversing the
loop from its boundary start half edge.
@param a starting vertex id
@return requested halfedge, or null if no such half edge exists in this loop
*/
_PolyhedralBoundedSolidHalfEdge* _PolyhedralBoundedSolidLoop::firstHalfEdgeAtVertex(int a)
{
    /// BORROW: `boundaryStartHalfEdgeRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid
    /// in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: `heRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* oldheRef;

    heRef = boundaryStartHalfEdgeRef;
    if ( heRef == 0 ) {
        return 0;
    }
    do {
        oldheRef = heRef;
        heRef = heRef->next();
        if ( heRef == 0 ) {
            // Loop is not closed!
            break;
        }

        if ( oldheRef->getStartingVertex()->getId() == a ) {
            return oldheRef;
        }

    } while ( heRef != boundaryStartHalfEdgeRef );
    return 0;
}

/**
Reverses the loop orientation, moving each parent edge reference (and its
side) to the following half edge, so the edges keep their half edges.
*/
void _PolyhedralBoundedSolidLoop::revert()
{
    long int n = halfEdgesList.size();

    if ( n <= 0 ) {
        return;
    }

    //-----------------------------------------------------------------
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    ArrayList<_PolyhedralBoundedSolidEdge*> edges(
        Collections<_PolyhedralBoundedSolidEdge*>::nCopies(n, (_PolyhedralBoundedSolidEdge*)NULL));
    ArrayList<BOOLEAN> sides(Collections<BOOLEAN>::nCopies(n, FALSE));
    long int i;

    for ( i = 0; i < n; i++ ) {
        heRef = halfEdgesList.get(i);
        // Degenerate loops can be left behind transiently after lkemr
        // during boolean finishing. They are not traversable via an edge.
        if ( heRef->getParentEdge() == 0 ) {
            return;
        }
        edges.get(i) = heRef->getParentEdge();
        sides.get(i) = FALSE;
        if ( heRef->getParentEdge()->getRightHalf() == heRef ) {
            sides.get(i) = TRUE;
        }
    }

    for ( i = 1; i < n; i++ ) {
        halfEdgesList.get(i)->setParentEdge(edges.get(i-1));
        if ( sides.get(i-1) ) {
            edges.get(i-1)->setRightHalf(halfEdgesList.get(i));
        }
        else {
            edges.get(i-1)->setLeftHalf(halfEdgesList.get(i));
        }
    }
    halfEdgesList.get(0)->setParentEdge(edges.get(i-1));
    if ( sides.get(i-1) ) {
        edges.get(i-1)->setRightHalf(halfEdgesList.get(0));
    }
    else {
        edges.get(i-1)->setLeftHalf(halfEdgesList.get(0));
    }

    //-----------------------------------------------------------------
    halfEdgesList.reverse();
}
