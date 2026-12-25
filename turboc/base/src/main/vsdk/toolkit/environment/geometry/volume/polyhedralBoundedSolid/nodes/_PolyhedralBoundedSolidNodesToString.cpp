#include <stddef.h>
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

// The descriptions of the nodes, with the same texts as the Java `toString`
// methods (used by the debugging traces of the operators)

String _PolyhedralBoundedSolidEdge::toString() const
{
    String msg = "Edge id " + Cpp98Support::toString(id) + ". Half1: ";
    if ( leftHalfRef == NULL ) {
        msg += "null. ";
    }
    else {
        msg += "vertex " + Cpp98Support::toString(leftHalfRef->getStartingVertex()->getId());
    }

    msg += " / Half2: ";

    if ( rightHalfRef == NULL ) {
        msg += "null. ";
    }
    else {
        msg += "vertex " + Cpp98Support::toString(rightHalfRef->getStartingVertex()->getId());
    }
    return String(msg.c_str());
}

String _PolyhedralBoundedSolidFace::toString() const
{
    String msg = "Face id [" + Cpp98Support::toString(id) + "], " +
        Cpp98Support::toString(boundariesList.size()) + " loops.";
    return String(msg.c_str());
}

String _PolyhedralBoundedSolidHalfEdge::toString()
{
    String msg = "HalfEdge id " + Cpp98Support::toString(id) + ". ";

    msg += "From vertex [" + Cpp98Support::toString(startingVertexRef->getId()) + "] ";
    msg += "to vertex [" + Cpp98Support::toString(next()->startingVertexRef->getId()) + "]. ";

    msg += "Parent face [" + Cpp98Support::toString(parentLoopRef->getParentFace()->getId()) + "]. ";
    if ( parentEdgeRef == NULL ) {
        msg += "<without parent edge>. ";
    }
    else {
        msg += "Parent edge " + Cpp98Support::toString(parentEdgeRef->getId()) + " ";
        if ( this == parentEdgeRef->getLeftHalf() ) {
            msg += "(left)";
        }
        else if ( this == parentEdgeRef->getRightHalf() ) {
            msg += "(right)";
        }
        else {
            msg += "(INCONSISTENT!)";
        }
        msg += ". ";
    }
    msg += "Next halfedge: " + Cpp98Support::toString(next()->id) + ".";
    return String(msg.c_str());
}

String _PolyhedralBoundedSolidLoop::toString() const
{
    String msg = "Loop, parent face " + Cpp98Support::toString(parentFaceRef->getId());
    return String(msg.c_str());
}

String _PolyhedralBoundedSolidVertex::toString() const
{
    /// OWN: deleted in this function.
    String* p = position.toString();
    String msg = "vertex id " + Cpp98Support::toString(id) + ". Position " +
        String(p->c_str()) + ". ";
    delete p;
    if ( emanatingHalfEdgeRef == NULL ) {
        msg += "No associated half-edge.";
    }
    else {
        msg += "H.E. " + Cpp98Support::toString(emanatingHalfEdgeRef->getId());
    }
    return String(msg.c_str());
}
