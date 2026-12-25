
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/// BORROW: string constant; never deleted.
static const char* const CLASS_NAME = "_PolyhedralBoundedSolidTopologicalValidator";

BOOLEAN _PolyhedralBoundedSolidTopologicalValidator::validateTopologicalIntegrity(
    PolyhedralBoundedSolid* solidRef)
{
    long int i;
    long int j;
    long int k;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidEdge* eRef;
    /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidEdge::getLeftHalf`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h2Ref;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;

    for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
        eRef = solidRef->getEdgesList().get(i);
        h1Ref = eRef->getRightHalf();
        h2Ref = eRef->getLeftHalf();
        if ( h1Ref == 0 || h2Ref == 0 ) {
            Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                "validateTopologicalIntegrity", "Edge with null halfedge!");
            return FALSE;
        }
        if ( h1Ref->getParentLoop()->getParentFace()->getParentSolid() !=
             h2Ref->getParentLoop()->getParentFace()->getParentSolid() ) {
            Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                "validateTopologicalIntegrity",
                "Edge belonging to two different solids!");
            return FALSE;
        }
    }

    ArrayList<int> edgeCount(Collections<int>::nCopies(solidRef->getEdgesList().size(), 0));

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        fRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef;
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heStartRef;

            lRef = fRef->getBoundariesList().get(j);
            heRef = lRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                    "validateTopologicalIntegrity",
                    String("Loop without starting halfedge\n") +
                    "Offending solid:\n" + solidRef->toString());
                return FALSE;
            }
            heStartRef = heRef;
            do {
                heRef = heRef->next();
                if ( heRef == 0 ) {
                    Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                        "validateTopologicalIntegrity", "Not closed loop!");
                    return FALSE;
                }
                for ( k = 0; k < (long int)edgeCount.size(); k++ ) {
                    if ( heRef->getParentEdge() == solidRef->getEdgesList().get(k) ) {
                        edgeCount.get(k)++;
                        break;
                    }
                }
            } while ( heRef != heStartRef );
        }
    }

    for ( i = 0; i < (long int)edgeCount.size(); i++ ) {
        if ( edgeCount.get(i) != 2 ) {
            Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                "validateTopologicalIntegrity",
                "Edges with different halfedges than 2!");
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN _PolyhedralBoundedSolidTopologicalValidator::validateBackPointers(
    PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    BOOLEAN ok = TRUE;
    long int i;
    long int j;
    long int k;
    String discarded;

    if ( msgRef == 0 ) {
        msgRef = &discarded;
    }
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            if ( loopRef->getBoundaryStartHalfEdge() == 0 ||
                 !loopRef->getHalfEdgesList().contains(
                     loopRef->getBoundaryStartHalfEdge()) ) {
                *msgRef += "  - Face [";
                *msgRef += Cpp98Support::toString(faceRef->getId()).c_str();
                *msgRef += "] has a loop whose start half-edge is not";
                *msgRef += " a member of the loop.\n";
                ok = FALSE;
            }
            for ( k = 0; k < loopRef->getHalfEdgesList().size(); k++ ) {
                if ( loopRef->getHalfEdgesList().get(k)->getParentLoop() != loopRef ) {
                    *msgRef += "  - Face [";
                    *msgRef += Cpp98Support::toString(faceRef->getId()).c_str();
                    *msgRef += "] has a half-edge whose parent loop";
                    *msgRef += " is another loop.\n";
                    ok = FALSE;
                    break;
                }
            }
        }
    }

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = solidRef->getVerticesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = vRef->getEmanatingHalfEdge();
        if ( heRef == 0 ) {
            *msgRef += "  - Vertex [";
            *msgRef += Cpp98Support::toString(vRef->getId()).c_str();
            *msgRef += "] has no emanating half-edge.\n";
            ok = FALSE;
        }
        else if ( heRef->getStartingVertex() != vRef ) {
            *msgRef += "  - Vertex [";
            *msgRef += Cpp98Support::toString(vRef->getId()).c_str();
            *msgRef += "] emanating half-edge starts at another";
            *msgRef += " vertex.\n";
            ok = FALSE;
        }
        else if ( heRef->getParentLoop() == 0 ||
                  !heRef->getParentLoop()->getHalfEdgesList().contains(heRef) ) {
            *msgRef += "  - Vertex [";
            *msgRef += Cpp98Support::toString(vRef->getId()).c_str();
            *msgRef += "] emanating half-edge is not a member of its";
            *msgRef += " loop.\n";
            ok = FALSE;
        }
    }
    return ok;
}
