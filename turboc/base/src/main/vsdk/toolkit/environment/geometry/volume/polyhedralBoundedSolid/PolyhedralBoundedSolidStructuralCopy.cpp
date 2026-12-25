//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

PolyhedralBoundedSolidStructuralCopy::PolyhedralBoundedSolidStructuralCopy()
{
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidStructuralCopy::copy(
    PolyhedralBoundedSolid* sourceRef)
{
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* target;
    TreeMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertices;
    TreeMap<_PolyhedralBoundedSolidEdge*,
        _PolyhedralBoundedSolidEdge*> edges;
    TreeMap<_PolyhedralBoundedSolidHalfEdge*,
        _PolyhedralBoundedSolidHalfEdge*> halfEdges;
    long i;
    long j;
    long k;

    if ( sourceRef == NULL ) {
        return NULL;
    }

    target = new PolyhedralBoundedSolid();

    for ( i = 0; i < sourceRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = sourceRef->getVerticesList().get(i);
        /// OWN: handed to list `getVerticesList`.
        _PolyhedralBoundedSolidVertex* c = new _PolyhedralBoundedSolidVertex(
            vRef->getPosition(), vRef->getId());
        target->getVerticesList().add(c);
        c->setDebugColor(vRef->getDebugColor());
        vertices.put(vRef, c);
    }
    for ( i = 0; i < sourceRef->getEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = sourceRef->getEdgesList().get(i);
        /// OWN: handed to list `getEdgesList`.
        _PolyhedralBoundedSolidEdge* c = new _PolyhedralBoundedSolidEdge();
        target->getEdgesList().add(c);
        c->setId(eRef->getId());
        c->setDebugColor(eRef->getDebugColor());
        edges.put(eRef, c);
    }
    for ( i = 0; i < sourceRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = sourceRef->getPolygonsList().get(i);
        /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`.
        _PolyhedralBoundedSolidFace* cf = new _PolyhedralBoundedSolidFace(
            target, fRef->getId());
        target->getPolygonsList().add(cf);
        for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* lRef = fRef->getBoundariesList().get(j);
            /// OWN: handed to `parentLoopRef`.
            _PolyhedralBoundedSolidLoop* cl = new _PolyhedralBoundedSolidLoop(
                cf);
            for ( k = 0; k < lRef->getHalfEdgesList().size(); k++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* heRef = lRef->getHalfEdgesList().get(k);
                /// OWN: handed to list `getHalfEdgesList`.
                _PolyhedralBoundedSolidHalfEdge* ch =
                    new _PolyhedralBoundedSolidHalfEdge(
                        mapVertex(vertices, target, heRef->getStartingVertex()), cl);
                ch->setId(heRef->getId());
                if ( heRef->getParentEdge() == NULL ) {
                    ch->setParentEdge(NULL);
                }
                else {
                    ch->setParentEdge(mapEdge(edges, target, heRef->getParentEdge()));
                }
                cl->getHalfEdgesList().add(ch);
                halfEdges.put(heRef, ch);
            }
            cl->setBoundaryStartHalfEdge(halfEdges.getOrDefault(
                lRef->getBoundaryStartHalfEdge(), (_PolyhedralBoundedSolidHalfEdge*)NULL));
        }
    }
    TreeSet<_PolyhedralBoundedSolidEdge*> edgeSet = edges.keySet();
    ArrayList<_PolyhedralBoundedSolidEdge*> edgeKeys(edgeSet.iterator());
    for ( i = 0; i < edgeKeys.size(); i++ ) {
        /// BORROW: element of `edgeKeys`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* keyRef = edgeKeys.get(i);
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* valueRef = *edges.get(keyRef);
        valueRef->setRightHalf(halfEdges.getOrDefault(
            keyRef->getRightHalf(), (_PolyhedralBoundedSolidHalfEdge*)NULL));
        valueRef->setLeftHalf(halfEdges.getOrDefault(
            keyRef->getLeftHalf(), (_PolyhedralBoundedSolidHalfEdge*)NULL));
    }
    TreeSet<_PolyhedralBoundedSolidVertex*> vertexSet = vertices.keySet();
    ArrayList<_PolyhedralBoundedSolidVertex*> vertexKeys(
        vertexSet.iterator());
    for ( i = 0; i < vertexKeys.size(); i++ ) {
        /// BORROW: element of `vertexKeys`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vertexKeyRef = vertexKeys.get(i);
        (*vertices.get(vertexKeyRef))->setEmanatingHalfEdge(halfEdges.getOrDefault(vertexKeyRef->getEmanatingHalfEdge(),
                (_PolyhedralBoundedSolidHalfEdge*)NULL));
    }
    target->setMaxVertexId(sourceRef->getMaxVertexId());
    target->setMaxFaceId(sourceRef->getMaxFaceId());
    target->setValidationState(sourceRef->isValid());
    return target;
}

/** A vertex referenced by a loop but missing from the vertex list. */
_PolyhedralBoundedSolidVertex* PolyhedralBoundedSolidStructuralCopy::mapVertex(
    TreeMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*>& vertices,
    PolyhedralBoundedSolid* targetRef,
    _PolyhedralBoundedSolidVertex* vRef)
{
    /// OWN: handed to list `getVerticesList`, returned to the caller.
    _PolyhedralBoundedSolidVertex* c = vertices.getOrDefault(vRef,
        (_PolyhedralBoundedSolidVertex*)NULL);
    if ( c == NULL && vRef != NULL ) {
        c = new _PolyhedralBoundedSolidVertex(vRef->getPosition(), vRef->getId());
        targetRef->getVerticesList().add(c);
        vertices.put(vRef, c);
    }
    return c;
}

/** An edge referenced by a half-edge but missing from the edge list. */
_PolyhedralBoundedSolidEdge* PolyhedralBoundedSolidStructuralCopy::mapEdge(
    TreeMap<_PolyhedralBoundedSolidEdge*,
        _PolyhedralBoundedSolidEdge*>& edges,
    PolyhedralBoundedSolid* targetRef,
    _PolyhedralBoundedSolidEdge* eRef)
{
    /// OWN: handed to list `getEdgesList`, returned to the caller.
    _PolyhedralBoundedSolidEdge* c = edges.getOrDefault(eRef,
        (_PolyhedralBoundedSolidEdge*)NULL);
    if ( c == NULL ) {
        c = new _PolyhedralBoundedSolidEdge();
        targetRef->getEdgesList().add(c);
        c->setId(eRef->getId());
        edges.put(eRef, c);
    }
    return c;
}
