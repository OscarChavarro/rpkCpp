//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar> > archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =


#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidBooleanTopologyPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"


typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;

/// BORROW: string constant; never deleted.
static const char* const CLASS_NAME = "PolyhedralBoundedSolidTopologyEditing";

static String str(int value)
{
    return String(Cpp98Support::toString(value).c_str());
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
static void remakeLoopBoundaryStartHalfEdgesReferences(PolyhedralBoundedSolid* solidRef)
{
    long int i;
    long int j;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            loopRef->setParentFace(faceRef);
            if ( loopRef->getHalfEdgesList().size() > 0 ) {
                loopRef->setBoundaryStartHalfEdge(loopRef->getHalfEdgesList().get(0));
            }
            else {
                loopRef->setBoundaryStartHalfEdge(0);
            }
        }
    }
}

/**
Finds a pair of coincident vertices between two loops so `loopGlue` can
start from a geometrically meaningful bridge instead of assuming each loop
starts at the matching vertex.

This helper is not part of the original [MANT1988] text; it was added to
make the implementation more robust when intermediate Boolean topology
leaves valid loops with arbitrary boundary start half-edges.
@param solidRef target solid instance
@param firstRef start half-edge of the first loop
@param secondRef start half-edge of the second loop
@param outH1Ref receives the matching half-edge of the first loop
@param outH2Ref receives the matching half-edge of the second loop
@return true when a match exists (Java returns a non null pair)
*/
/// BORROW: `solidRef`, `outH1Ref`, `outH2Ref`: valid during the call; never deleted here.
/// ARENA: `firstRef`, `secondRef`: half-edge of the `halfEdgesList` of its loop; deleted with the
/// solid.
static BOOLEAN findMatchingLoopVertices(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* firstRef,
    _PolyhedralBoundedSolidHalfEdge* secondRef,
    _PolyhedralBoundedSolidHalfEdge** outH1Ref,
    _PolyhedralBoundedSolidHalfEdge** outH2Ref)
{
    ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    if ( firstRef == 0 || secondRef == 0 ) {
        return FALSE;
    }

    /// BORROW: parameter `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1Ref = firstRef;
    do {
        /// BORROW: parameter `secondRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid
        /// in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* h2Ref = secondRef;
        do {
            if ( h1Ref->vertexPositionMatch(h2Ref, numericContext.bigEpsilon()) ) {
                *outH1Ref = h1Ref;
                *outH2Ref = h2Ref;
                return TRUE;
            }
            h2Ref = h2Ref->next();
        } while ( h2Ref != secondRef );
        h1Ref = h1Ref->next();
    } while ( h1Ref != firstRef );

    return FALSE;
}

/**
Detects loops that do not contain enough distinct geometric vertices to
describe an area.

This helper is not part of the original [MANT1988] text; it was added to
make the implementation more robust when cleanup stages produce collapsed
loops that should be removed instead of glued as regular rings.
@param solidRef target solid instance
@param loopRef loop to evaluate
@return true when the loop is degenerate, false otherwise
*/
/// BORROW: `solidRef`, `loopRef`: valid during the call; never deleted here.
static BOOLEAN isDegenerateLoop(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidLoop* loopRef)
{
    if ( loopRef == 0 || loopRef->getHalfEdgesList().size() < 3 ) {
        return TRUE;
    }

    ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    int distinctCount = 0;
    long int i;
    for ( i = 0; i < loopRef->getHalfEdgesList().size(); i++ ) {
        long int j;
        for ( j = 0; j < i; j++ ) {
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                    loopRef->getHalfEdgesList().get(i)->getStartingVertex()->getPosition(),
                    loopRef->getHalfEdgesList().get(j)->getStartingVertex()->getPosition(),
                    numericContext) ) {
                // Self-touching loop: vertex i shares position with vertex j.
                // This creates a figure-8 boundary that cannot bound a valid face.
                Logger::reportMessage(CLASS_NAME, Logger::WARNING,
                    "isDegenerateLoop",
                    String("finish: skipped degenerate loop with self-touching boundary ") +
                    "(vertex " + str(loopRef->getHalfEdgesList().get(i)->getStartingVertex()->getId()) +
                    " coincides with vertex " +
                    str(loopRef->getHalfEdgesList().get(j)->getStartingVertex()->getId()) + ")");
                return TRUE;
            }
        }
        distinctCount++;
    }
    // A valid face boundary needs at least 3 geometrically distinct vertices.
    return distinctCount < 3;
}

/**
Removes a loop reference from a face without applying a full Euler
operator, for cases where the loop has already collapsed geometrically.

This helper is not part of the original [MANT1988] text; it was added to
make the implementation more robust around degenerate intermediate loops
created by Boolean cleanup.
@param solidRef owner solid, which keeps the removed nodes until its end
@param faceRef owner face
@param loopRef loop to remove
*/
/// BORROW: `solidRef`, `faceRef`: valid during the call; never deleted here.
/// ARENA: `loopRef`: loop of the solid; moved to `retiredLoops`; deleted with the solid.
static void removeLoop(PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* faceRef,
    _PolyhedralBoundedSolidLoop* loopRef)
{
    long int i;
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        if ( faceRef->getBoundariesList().get(i) == loopRef ) {
            long int j;
            faceRef->getBoundariesList().remove(i);
            for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
                solidRef->retireHalfEdge(loopRef->getHalfEdgesList().get(j));
            }
            solidRef->retireLoop(loopRef);
            return;
        }
    }
}

/// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
static BOOLEAN planesCoincidentIgnoringOrientation(
    const InfinitePlane* aRef,
    const InfinitePlane* bRef,
    double tolerance)
{
    return _PolyhedralBoundedSolidBooleanTopologyPredicates
        ::planesCoincidentIgnoringOrientation(aRef, bRef, tolerance);
}

/// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
static BOOLEAN loopsCoincident(
    _PolyhedralBoundedSolidLoop* aRef,
    _PolyhedralBoundedSolidLoop* bRef,
    const ToleranceContext& numericContext)
{
    return _PolyhedralBoundedSolidBooleanTopologyPredicates
        ::loopsCoincident(aRef, bRef, numericContext);
}

/**
Detects the duplicated coplanar-ring configuration that can appear after
boolean result integration. The reorganization is meant to expose the
pair of coincident loops that `loopglue` consumes in section
[MANT1988].12.4.2, as required by the maximal-face cleanup from section
[MANT1988].15.5 and the finishing stage of program [MANT1988].15.15.
@param solidRef target solid instance
@param multiLoopFaceRef multi-loop candidate face
@param simpleFaceRef single-loop candidate face
@param numericContext numeric tolerance context
@return true when a reduction was applied, false otherwise
*/
/// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
/// ARENA: `multiLoopFaceRef`, `simpleFaceRef`: face of the solid's `polygonsList`; deleted with the
/// solid.
static BOOLEAN reduceCoincidentSimpleFaceOnMultiLoopFace(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* multiLoopFaceRef,
    _PolyhedralBoundedSolidFace* simpleFaceRef,
    const ToleranceContext& numericContext)
{
    ArrayList<_PolyhedralBoundedSolidLoop*> coincidentLoops;
    ArrayList<_PolyhedralBoundedSolidLoop*> loopsToMove;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* simpleLoopRef;
    /// BORROW: element of `coincidentLoops`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* outerGlueLoopRef;
    /// BORROW: element of `coincidentLoops`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* duplicateGlueLoopRef;
    long int i;

    if ( multiLoopFaceRef == 0 || simpleFaceRef == 0 ||
         multiLoopFaceRef == simpleFaceRef ) {
        return FALSE;
    }
    if ( multiLoopFaceRef->getBoundariesList().size() < 2 ||
         simpleFaceRef->getBoundariesList().size() != 1 ) {
        return FALSE;
    }
    /// OWN: deleted in this function.
    InfinitePlane* multiLoopPlane = multiLoopFaceRef->getContainingPlane();
    /// OWN: deleted in this function.
    InfinitePlane* simplePlane = simpleFaceRef->getContainingPlane();
    BOOLEAN coincidentPlanes = multiLoopPlane != 0 && simplePlane != 0 &&
        planesCoincidentIgnoringOrientation(multiLoopPlane, simplePlane,
            numericContext.epsilon());
    delete multiLoopPlane;
    delete simplePlane;
    if ( !coincidentPlanes ) {
        return FALSE;
    }

    simpleLoopRef = simpleFaceRef->getBoundariesList().get(0);
    for ( i = 0; i < multiLoopFaceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* candidateRef;
        candidateRef = multiLoopFaceRef->getBoundariesList().get(i);
        if ( loopsCoincident(candidateRef, simpleLoopRef, numericContext) ) {
            coincidentLoops.add(candidateRef);
        }
    }

    if ( coincidentLoops.size() < 2 ) {
        return FALSE;
    }

    outerGlueLoopRef = coincidentLoops.get(0);
    duplicateGlueLoopRef = coincidentLoops.get(1);
    for ( i = 0; i < multiLoopFaceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* candidateRef;
        candidateRef = multiLoopFaceRef->getBoundariesList().get(i);
        if ( candidateRef != outerGlueLoopRef && candidateRef != duplicateGlueLoopRef ) {
            loopsToMove.add(candidateRef);
        }
    }

    if ( loopsToMove.size() == 0 ) {
        return FALSE;
    }

    for ( i = 0; i < loopsToMove.size(); i++ ) {
        if ( !PolyhedralBoundedSolidEulerOperators::lringmv(
                solidRef, loopsToMove.get(i), simpleFaceRef, FALSE) ) {
            return FALSE;
        }
    }

    if ( multiLoopFaceRef->getBoundariesList().size() != 2 ) {
        return FALSE;
    }

    PolyhedralBoundedSolidEulerOperators::lringmv(
        solidRef, outerGlueLoopRef, multiLoopFaceRef, TRUE);
    PolyhedralBoundedSolidTopologyEditing::loopGlue(solidRef, multiLoopFaceRef->getId());
    return TRUE;
}

/// BORROW: `multiLoopFaceRef`, `simpleFaceRef`: valid during the call; never deleted here.
static int countCoincidentLoops(
    _PolyhedralBoundedSolidFace* multiLoopFaceRef,
    _PolyhedralBoundedSolidFace* simpleFaceRef,
    const ToleranceContext& numericContext)
{
    long int i;
    int coincidentCount;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* simpleLoopRef;

    if ( multiLoopFaceRef == 0 || simpleFaceRef == 0 ||
         multiLoopFaceRef->getBoundariesList().size() < 2 ||
         simpleFaceRef->getBoundariesList().size() != 1 ) {
        return 0;
    }

    simpleLoopRef = simpleFaceRef->getBoundariesList().get(0);
    coincidentCount = 0;
    for ( i = 0; i < multiLoopFaceRef->getBoundariesList().size(); i++ ) {
        if ( loopsCoincident(multiLoopFaceRef->getBoundariesList().get(i), simpleLoopRef,
                numericContext) ) {
            coincidentCount++;
        }
    }
    return coincidentCount;
}

/// BORROW: `faceARef`, `faceBRef`: valid during the call; never deleted here.
static BOOLEAN hasCoincidentMultiLoopReductionCandidate(
    _PolyhedralBoundedSolidFace* faceARef,
    _PolyhedralBoundedSolidFace* faceBRef,
    const ToleranceContext& numericContext)
{
    return countCoincidentLoops(faceARef, faceBRef, numericContext) >= 2 ||
           countCoincidentLoops(faceBRef, faceARef, numericContext) >= 2;
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
/// ARENA: `edgeRef`: edge of the solid; moved to `retiredEdges`; deleted with the solid.
static void removeEdgeRecord(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidEdge* edgeRef)
{
    long int i;

    if ( edgeRef == 0 ) {
        return;
    }

    for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
        if ( solidRef->getEdgesList().get(i) == edgeRef ) {
            solidRef->getEdgesList().remove(i);
            solidRef->retireEdge(edgeRef);
            return;
        }
    }
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
/// ARENA: `faceRef`: face of the solid; taken out of `polygonsList` here when it has no loops.
/// ARENA: `loopRef`: loop of `face`; taken out of its `boundariesList` here when it is empty.
static void removeEmptyLoopAndFaceIfNeeded(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* faceRef,
    _PolyhedralBoundedSolidLoop* loopRef)
{
    if ( faceRef == 0 || loopRef == 0 ) {
        return;
    }

    if ( loopRef->getHalfEdgesList().size() == 0 ) {
        if ( faceRef->getBoundariesList().locateWindowAtElem(loopRef) ) {
            faceRef->getBoundariesList().removeElemAtWindow();
            solidRef->retireLoop(loopRef);
        }
    }

    if ( faceRef->getBoundariesList().size() == 0 ) {
        if ( solidRef->getPolygonsList().locateWindowAtElem(faceRef) ) {
            solidRef->getPolygonsList().removeElemAtWindow();
            solidRef->retireFace(faceRef);
        }
    }
}

/**
Repairs a duplicated geometric strut represented as two consecutive
topological edges over the same geometric segment, each mirrored on
different faces.

This helper is not part of the original [MANT1988] text; it was added to
make the implementation more robust when `maximizeFaces` encounters the
kind of duplicated geometric strut that can survive Boolean connect/finish.
@param solidRef target solid instance
@param firstRef first consecutive half-edge
@param secondRef second consecutive half-edge
@param iteration current cleanup iteration
@return true when a repair was applied, false otherwise
*/
/// BORROW: `solidRef`: valid during the call; never deleted here.
/// ARENA: `firstRef`, `secondRef`: half-edge of the solid; taken out of its loop here.
static BOOLEAN zipConsecutiveGeometricDanglingEdgePair(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* firstRef,
    _PolyhedralBoundedSolidHalfEdge* secondRef,
    int iteration)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstMirrorRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidHalfEdge* secondMirrorRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidEdge* keptEdgeRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidEdge* droppedEdgeRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* degenerateLoopRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* degenerateFaceRef;

    (void)iteration;
    firstMirrorRef = firstRef->mirrorHalfEdge();
    secondMirrorRef = secondRef->mirrorHalfEdge();
    if ( firstMirrorRef == 0 || secondMirrorRef == 0 ||
         firstMirrorRef->getParentLoop() == 0 || secondMirrorRef->getParentLoop() == 0 ||
         firstMirrorRef->getParentLoop()->getParentFace() == 0 ||
         secondMirrorRef->getParentLoop()->getParentFace() == 0 ||
         firstMirrorRef->getParentLoop()->getParentFace() ==
         secondMirrorRef->getParentLoop()->getParentFace() ) {
        return FALSE;
    }

    keptEdgeRef = firstRef->getParentEdge();
    droppedEdgeRef = secondRef->getParentEdge();
    degenerateLoopRef = firstRef->getParentLoop();
    degenerateFaceRef = degenerateLoopRef->getParentFace();

    degenerateLoopRef->unlistHalfEdge(firstRef);
    degenerateLoopRef->unlistHalfEdge(secondRef);
    solidRef->retireHalfEdge(firstRef);
    solidRef->retireHalfEdge(secondRef);

    removeEdgeRecord(solidRef, droppedEdgeRef);
    keptEdgeRef->setRightHalf(firstMirrorRef);
    keptEdgeRef->setLeftHalf(secondMirrorRef);
    firstMirrorRef->setParentEdge(keptEdgeRef);
    secondMirrorRef->setParentEdge(keptEdgeRef);

    PolyhedralBoundedSolidEulerOperators::lkef(solidRef, firstMirrorRef, secondMirrorRef);
    removeEmptyLoopAndFaceIfNeeded(solidRef, degenerateFaceRef, degenerateLoopRef);
    return TRUE;
}

/**
Searches the solid for a duplicated geometric strut that can be repaired
by `zipConsecutiveGeometricDanglingEdgePair`.

This helper is not part of the original [MANT1988] text; it was added to
make the implementation more robust by broadening maximal-face cleanup
beyond the exact topological cases described in the book.
@param solidRef target solid instance
@param numericContext numeric tolerance context
@param iteration current cleanup iteration
@return true when a repair was applied, false otherwise
*/
/// BORROW: `solidRef`: valid during the call; never deleted here.
static BOOLEAN zipConsecutiveGeometricDanglingEdgePairs(
    PolyhedralBoundedSolid* solidRef,
    const ToleranceContext& numericContext,
    int iteration)
{
    long int i;
    long int j;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* secondRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstMirrorRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidHalfEdge* secondMirrorRef;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
            long int k;

            if ( loopRef->getHalfEdgesList().size() < 2 ) {
                continue;
            }

            for ( k = 0; k < loopRef->getHalfEdgesList().size(); k++ ) {
                firstRef = loopRef->getHalfEdgesList().get(k);
                secondRef = firstRef->next();
                if ( secondRef == 0 || firstRef == secondRef ||
                     firstRef->getParentEdge() == 0 ||
                     secondRef->getParentEdge() == 0 ||
                     firstRef->getParentEdge() == secondRef->getParentEdge() ||
                     firstRef->getStartingVertex() == 0 ||
                     secondRef->getStartingVertex() == 0 ) {
                    continue;
                }

                if ( !PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                        firstRef->getStartingVertex()->getPosition(),
                        secondRef->getStartingVertex()->getPosition(),
                        numericContext) ) {
                    continue;
                }

                firstMirrorRef = firstRef->mirrorHalfEdge();
                secondMirrorRef = secondRef->mirrorHalfEdge();
                if ( firstMirrorRef == 0 || secondMirrorRef == 0 ||
                     firstMirrorRef->getParentLoop() == 0 ||
                     secondMirrorRef->getParentLoop() == 0 ||
                     firstMirrorRef->getParentLoop()->getParentFace() == 0 ||
                     secondMirrorRef->getParentLoop()->getParentFace() == 0 ||
                     firstMirrorRef->getParentLoop()->getParentFace() ==
                     secondMirrorRef->getParentLoop()->getParentFace() ) {
                    continue;
                }

                /// OWN: deleted in this function.
                InfinitePlane* firstMirrorPlane =
                    firstMirrorRef->getParentLoop()->getParentFace()->getContainingPlane();
                /// OWN: deleted in this function.
                InfinitePlane* secondMirrorPlane =
                    secondMirrorRef->getParentLoop()->getParentFace()->getContainingPlane();
                BOOLEAN coincident = firstMirrorPlane != 0 &&
                    secondMirrorPlane != 0 &&
                    planesCoincidentIgnoringOrientation(
                        firstMirrorPlane,
                        secondMirrorPlane,
                        numericContext.epsilon());
                delete firstMirrorPlane;
                delete secondMirrorPlane;
                if ( !coincident ) {
                    continue;
                }

                return zipConsecutiveGeometricDanglingEdgePair(
                    solidRef, firstRef, secondRef, iteration);
            }
        }
    }
    return FALSE;
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
static void remakeEmanatingHalfedgesReferences(PolyhedralBoundedSolid* solidRef)
{
    PolyhedralBoundedSolidRepair::remakeEmanatingHalfEdgeReferences(solidRef);
}

/// BORROW: `startRef`: valid during the call; never deleted here.
static void appendLoopPoints(_PolyhedralBoundedSolidHalfEdge* startRef,
    ArrayList<Vector3Dd>& points)
{
    /// BORROW: parameter `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* curRef = startRef;
    if ( curRef != 0 ) {
        do {
            if ( curRef->getStartingVertex() != 0 ) {
                points.add(curRef->getStartingVertex()->getPosition());
            }
            curRef = curRef->next();
        } while ( curRef != 0 && curRef != startRef );
    }
}

/**
Section 9.3 planarity guard: collects vertices from both loops of an edge's
two adjacent faces and checks that all combined points are coplanar.
Prevents `maximizeFaces` from merging two faces whose union would be
non-planar even though their individual planes nominally overlap.
*/
/// BORROW: `rightHalfRef`, `leftHalfRef`: valid during the call; never deleted here.
static BOOLEAN wouldMergedFaceBeCoplanar(
    _PolyhedralBoundedSolidHalfEdge* rightHalfRef,
    _PolyhedralBoundedSolidHalfEdge* leftHalfRef,
    const ToleranceContext& numericContext)
{
    ArrayList<Vector3Dd> points;

    appendLoopPoints(rightHalfRef->getParentLoop()->getBoundaryStartHalfEdge(), points);
    appendLoopPoints(leftHalfRef->getParentLoop()->getBoundaryStartHalfEdge(), points);
    return PolyhedralBoundedSolidGeometricValidator
        ::validateFacePointsAreCoplanar(points, numericContext);
}

/**
Bounding box diagonal of the semiloop that starts after `heStartRef` and
stops at `heStopRef`, with the box seeded inverted from the solid min-max
values (as in the Java version).
*/
/// BORROW: `minmaxRef`, `heStartRef`, `heStopRef`: valid during the call; never deleted here.
static double semiloopExtent(
    const double* minmaxRef,
    _PolyhedralBoundedSolidHalfEdge* heStartRef,
    _PolyhedralBoundedSolidHalfEdge* heStopRef)
{
    Vector3Dd min(minmaxRef[3], minmaxRef[4], minmaxRef[5]);
    Vector3Dd max(minmaxRef[0], minmaxRef[1], minmaxRef[2]);
    Vector3Dd p;
    /// BORROW: parameter `heStartRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef = heStartRef;

    do {
        heRef = heRef->next();
        if ( heRef == 0 ) {
            // Loop is not closed!
            break;
        }
        p = heRef->getStartingVertex()->getPosition();
        if ( p.x() > max.x() ) max = max.withX(p.x());
        if ( p.y() > max.y() ) max = max.withY(p.y());
        if ( p.z() > max.z() ) max = max.withZ(p.z());
        if ( p.x() < min.x() ) min = min.withX(p.x());
        if ( p.y() < min.y() ) min = min.withY(p.y());
        if ( p.z() < min.z() ) min = min.withZ(p.z());
    } while ( heRef != heStartRef && heRef != heStopRef );
    return max.subtract(min).length();
}


void PolyhedralBoundedSolidTopologyEditing::loopGlue(PolyhedralBoundedSolid* solidRef, int faceId)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* faceRef;

    faceRef = solidRef->findFace(faceId);
    if ( faceRef == 0 ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING, "loopGlue",
            String("Face ") + str(faceId) + " not found.");
        return;
    }
    loopGlue(solidRef, faceRef);
}

void PolyhedralBoundedSolidTopologyEditing::loopGlue(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* faceRef)
{
    if ( faceRef == 0 ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING, "loopGlue",
            "Null face received.");
        return;
    }
    if ( faceRef->getBoundariesList().size() < 2 ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING, "loopGlue",
            String("Face ") + str(faceRef->getId()) +
            " does not contain at least two loops.");
        return;
    }

    //-----------------------------------------------------------------
    /// BORROW: `h1nextRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1Ref = 0;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* h2Ref = 0;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* h1nextRef;

    BOOLEAN gluePairFound = FALSE;
    long int i;
    long int j;
    for ( i = 0; i < faceRef->getBoundariesList().size() && !gluePairFound; i++ ) {
        for ( j = i + 1; j < faceRef->getBoundariesList().size(); j++ ) {
            gluePairFound = findMatchingLoopVertices(
                solidRef,
                faceRef->getBoundariesList().get(i)->getBoundaryStartHalfEdge(),
                faceRef->getBoundariesList().get(j)->getBoundaryStartHalfEdge(),
                &h1Ref, &h2Ref);
            if ( gluePairFound ) {
                break;
            }
        }
    }

    if ( !gluePairFound ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING, "loopGlue",
            "No matching starting vertex found between candidate loops.");
        return;
    }

    if ( isDegenerateLoop(solidRef, h1Ref->getParentLoop()) &&
         isDegenerateLoop(solidRef, h2Ref->getParentLoop()) ) {
        removeLoop(solidRef, faceRef, h1Ref->getParentLoop());
        removeLoop(solidRef, faceRef, h2Ref->getParentLoop());
        remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
        return;
    }
    // Section 9.5: A degenerate ring (size < 3) cannot be bridged by lmekr
    // without creating a self-loop edge. The gluePair search may return
    // either loop as h1 or h2 - check both to cover the swapped case.
    if ( isDegenerateLoop(solidRef, h2Ref->getParentLoop()) ) {
        removeLoop(solidRef, faceRef, h2Ref->getParentLoop());
        remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
        return;
    }
    if ( isDegenerateLoop(solidRef, h1Ref->getParentLoop()) ) {
        removeLoop(solidRef, faceRef, h1Ref->getParentLoop());
        remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
        return;
    }

    PolyhedralBoundedSolidEulerOperators::lmekr(solidRef, h1Ref, h2Ref);
    PolyhedralBoundedSolidEulerOperators::lkev(
        solidRef, h1Ref->previous(), h2Ref->previous());

    while ( h1Ref->next() != h2Ref ) {
        h1nextRef = h1Ref->next();
        PolyhedralBoundedSolidEulerOperators::lmef(
            solidRef,
            h1Ref->next(),
            h1Ref->previous(),
            solidRef->getMaxFaceId() + 1);
        PolyhedralBoundedSolidEulerOperators::lkev(
            solidRef,
            h1Ref->next(),
            (h1Ref->next())->mirrorHalfEdge());
        PolyhedralBoundedSolidEulerOperators::lkef(
            solidRef,
            h1Ref->mirrorHalfEdge(),
            h1Ref);
        h1Ref = h1nextRef;
    }
    PolyhedralBoundedSolidEulerOperators::lkef(
        solidRef,
        h1Ref->mirrorHalfEdge(),
        h1Ref);
    remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
}

void PolyhedralBoundedSolidTopologyEditing::compactIds(PolyhedralBoundedSolid* solidRef)
{
    long int i;
    long int j;

    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        solidRef->getVerticesList().get(i)->setId((int)(i + 1));
    }
    solidRef->setMaxVertexId((int)i);
    for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
        solidRef->getEdgesList().get(i)->setId((int)(i + 1));
    }

    int k = 1;
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        faceRef->setId((int)(i + 1));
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

            loopRef = faceRef->getBoundariesList().get(j);

            heRef = loopRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                continue;
            }
            heStartRef = heRef;
            do {
                heRef->setId(k);
                k++;
                heRef = heRef->next();
                if ( heRef == 0 ) {
                    break;
                }
            } while ( heRef != heStartRef );
        }
    }
    solidRef->setMaxFaceId((int)i);
}

void PolyhedralBoundedSolidTopologyEditing::maximizeFaces(PolyhedralBoundedSolid* solidRef)
{
    long int i;
    long int j;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidEdge* eRef;
    /// BORROW: `heStartRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    Vector3Dd p0;
    Vector3Dd p1;
    Vector3Dd p2;
    /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`, result of
    /// `_PolyhedralBoundedSolidEdge::getLeftHalf`, result of
    /// `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* heStartRef;
    BOOLEAN restart;
    int iteration;

    restart = TRUE;
    iteration = 0;
    while ( restart ) {
        restart = FALSE;
        iteration++;
        ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
        remakeEmanatingHalfedgesReferences(solidRef);
        //- Collapse residual line-faces --------------------------------
        for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef;
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef;
            /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in
            /// this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* collapseHeRef;
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this
            /// function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* neighborHeRef;

            faceRef = solidRef->getPolygonsList().get(i);
            if ( faceRef->getBoundariesList().size() != 1 ) {
                continue;
            }
            loopRef = faceRef->getBoundariesList().get(0);
            if ( loopRef->getHalfEdgesList().size() != 2 ) {
                continue;
            }
            collapseHeRef = loopRef->getBoundaryStartHalfEdge();
            if ( collapseHeRef == 0 ) {
                continue;
            }
            neighborHeRef = collapseHeRef->mirrorHalfEdge();
            if ( collapseHeRef->getParentEdge() == 0 || neighborHeRef == 0 ||
                 neighborHeRef->getParentLoop() == 0 ||
                 neighborHeRef->getParentLoop()->getParentFace() == 0 ||
                 neighborHeRef->getParentLoop()->getParentFace() == faceRef ) {
                continue;
            }
            PolyhedralBoundedSolidEulerOperators::lkef(
                solidRef, collapseHeRef, neighborHeRef);
            restart = TRUE;
            break;
        }
        if ( restart ) {
            continue;
        }

        //- Eliminate null edges --------------------------------------
        for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
            eRef = solidRef->getEdgesList().get(i);
            p1 = eRef->getRightHalf()->getStartingVertex()->getPosition();
            p2 = eRef->getLeftHalf()->getStartingVertex()->getPosition();
            if ( PolyhedralBoundedSolidNumericPolicy
                ::pointsCoincident(p1, p2, numericContext) ) {
                PolyhedralBoundedSolidEulerOperators::lkev(
                    solidRef, eRef->getRightHalf(), eRef->getLeftHalf());
                restart = TRUE;
                break;
            }
        }
        if ( restart ) {
            continue;
        }

        //- Zip duplicated geometric struts ---------------------------
        if ( zipConsecutiveGeometricDanglingEdgePairs(
                solidRef, numericContext, iteration) ) {
            restart = TRUE;
            continue;
        }

        //- Join coplanar faces ---------------------------------------
        for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
            eRef = solidRef->getEdgesList().get(i);
            /// OWN: deleted in this function.
            InfinitePlane* a =
                eRef->getRightHalf()->getParentLoop()->getParentFace()->getContainingPlane();
            /// OWN: deleted in this function.
            InfinitePlane* b =
                eRef->getLeftHalf()->getParentLoop()->getParentFace()->getContainingPlane();
            BOOLEAN planesOverlap = a != 0 && b != 0 &&
                a->overlapsWith(*b, numericContext.epsilon());
            delete a;
            delete b;
            if ( eRef->getRightHalf()->getParentLoop()->getParentFace() ==
                 eRef->getLeftHalf()->getParentLoop()->getParentFace() &&
                 eRef->getRightHalf()->getParentLoop() != eRef->getLeftHalf()->getParentLoop() ) {
                // Case 1: need to remove an edge separating to
                // different coplanar faces (join faces). Order doesn't
                // matter.
                PolyhedralBoundedSolidEulerOperators::lkemr(
                    solidRef, eRef->getRightHalf(), eRef->getLeftHalf());
                restart = TRUE;
                break;
            }
            else if ( planesOverlap &&
                      eRef->getRightHalf()->getParentLoop() != eRef->getLeftHalf()->getParentLoop() ) {
                if ( hasCoincidentMultiLoopReductionCandidate(
                         eRef->getRightHalf()->getParentLoop()->getParentFace(),
                         eRef->getLeftHalf()->getParentLoop()->getParentFace(),
                         numericContext) ) {
                    continue;
                }
                // Section 9.3 guard: even though both face planes overlap,
                // the merged polygon may be non-planar due to floating-point
                // drift (e.g. triangulated curved surfaces). Skip if the
                // combined vertex set is not coplanar.
                if ( !wouldMergedFaceBeCoplanar(
                         eRef->getRightHalf(), eRef->getLeftHalf(), numericContext) ) {
                    continue;
                }
                PolyhedralBoundedSolidEulerOperators::lkef(
                    solidRef, eRef->getRightHalf(), eRef->getLeftHalf());
                restart = TRUE;
                break;
            }
            else if ( eRef->getRightHalf()->getParentLoop()->getParentFace() ==
                      eRef->getLeftHalf()->getParentLoop()->getParentFace() &&
                      eRef->getRightHalf()->getParentLoop() == eRef->getLeftHalf()->getParentLoop() &&
                      (eRef->getLeftHalf() == eRef->getRightHalf()->next() ||
                       eRef->getRightHalf() == eRef->getLeftHalf()->next()) ) {
                // Case 3:. Need to remove a dangling edge, with two
                // half-edges lying over the same face. Do not remove any
                // face, rather, remove the dangling edge and its dangling
                // vertex. To test, use object from figure [MANT1988].15.1.
                // or code from SimpleTestGeometryLibrary method
                // createTestObjectPairMANT1988_15_1
                if ( eRef->getLeftHalf() == eRef->getRightHalf()->next() ) {
                    heStartRef = eRef->getLeftHalf();
                }
                else {
                    heStartRef = eRef->getRightHalf();
                }
                PolyhedralBoundedSolidEulerOperators::lkev(
                    solidRef, heStartRef, heStartRef->mirrorHalfEdge());
                restart = TRUE;
                break;
            }
            else if ( eRef->getRightHalf()->getParentLoop()->getParentFace() ==
                      eRef->getLeftHalf()->getParentLoop()->getParentFace() &&
                      eRef->getRightHalf()->getParentLoop() == eRef->getLeftHalf()->getParentLoop() &&
                      (eRef->getLeftHalf() != eRef->getRightHalf()->next() &&
                       eRef->getRightHalf() != eRef->getLeftHalf()->next()) ) {
                // Case 4. Need to remove an edge on a self-intersecting
                // loop, causing that loop to break on two rings. To test
                // use "buildCsgTest4" pair on
                // PolyhedralBoundedSolidModelingTools testsuite program
                // (union of two L-shaped boxes to form a hollowed brick).
                // It is important to break the loops in such a way that
                // bigger loop be the first loop, and smaller loop is the
                // inner ring.
                /// OWN: deleted in this function.
                double* minmax = solidRef->getMinMax();

                // Estimate the size of semiloop starting at e.leftHalf
                double leftDistance =
                    semiloopExtent(minmax, eRef->getLeftHalf(), eRef->getRightHalf());

                // Estimate the size of semiloop starting at e.rightHalf
                double rightDistance =
                    semiloopExtent(minmax, eRef->getRightHalf(), eRef->getLeftHalf());
                delete[] minmax;

                // Determine outer loop acording to major extent
                /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`, result of
                /// `_PolyhedralBoundedSolidEdge::getLeftHalf`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* heOuterRef;
                /// BORROW: result of `_PolyhedralBoundedSolidEdge::getRightHalf`, result of
                /// `_PolyhedralBoundedSolidEdge::getLeftHalf`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* heInnerRef;

                if ( leftDistance > rightDistance ) {
                    heOuterRef = eRef->getLeftHalf();
                    heInnerRef = eRef->getRightHalf();
                }
                else {
                    heOuterRef = eRef->getRightHalf();
                    heInnerRef = eRef->getLeftHalf();
                }
                PolyhedralBoundedSolidEulerOperators::lkemr(
                    solidRef, heInnerRef, heOuterRef);
                restart = TRUE;
                break;
            }
        }
        if ( restart ) {
            continue;
        }

        //- Merge coplanar overlapping faces when one lies entirely over
        //- another that already carries rings. This completes the
        //- "maximal face" reduction expected by [MANT1988].15.5.
        // Which faces have a plane is computed once per sweep (Stage G):
        // the sweep restarts as soon as a reduction changes the solid.
        ArrayList<BOOLEAN> hasPlane;
        for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
            /// OWN: deleted in this function.
            InfinitePlane* plane =
                solidRef->getPolygonsList().get(i)->getContainingPlane();
            hasPlane.add(plane != 0);
            delete plane;
        }
        for ( i = 0; i < solidRef->getPolygonsList().size() && !restart; i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceARef = solidRef->getPolygonsList().get(i);
            if ( !hasPlane.get(i) ) {
                continue;
            }
            for ( j = i + 1; j < solidRef->getPolygonsList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidFace* faceBRef = solidRef->getPolygonsList().get(j);
                if ( !hasPlane.get(j) ) {
                    continue;
                }

                if ( reduceCoincidentSimpleFaceOnMultiLoopFace(
                         solidRef, faceARef, faceBRef, numericContext) ||
                     reduceCoincidentSimpleFaceOnMultiLoopFace(
                         solidRef, faceBRef, faceARef, numericContext) ) {
                    restart = TRUE;
                    break;
                }
            }
        }
        if ( restart ) {
            continue;
        }

        //- Eliminate vertices between colinear edges -----------------
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heMirrorRef;
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef;
        int nedges;

        for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
            vRef = solidRef->getVerticesList().get(i);
            heStartRef = vRef->getEmanatingHalfEdge();
            if ( heStartRef == 0 ) {
                continue;
            }
            heRef = heStartRef;
            nedges = 0;
            j = 0;
            do {
                nedges++;
                if ( nedges > 2 ) break;

                if ( heRef == 0 ) {
                    throw VSDKFatalException(
                        "maximizeFaces: Inconsistent model! Null HalfEdge. Check.");
                }

                heMirrorRef = heRef->mirrorHalfEdge();
                if ( heMirrorRef == 0 ) {
                    nedges = 0;
                    continue;
                }

                heRef = heMirrorRef->next();
                if ( heRef == 0 ) {
                    throw VSDKFatalException(
                        "maximizeFaces: Inconsistent model! HalfEdge without next. Check.");
                }
                j++;
            } while ( heRef != heStartRef );

            if ( nedges == 2 ) {
                p0 = heStartRef->getStartingVertex()->getPosition();
                p1 = heStartRef->next()->getStartingVertex()->getPosition().subtract(p0);
                p2 = heStartRef->previous()->getStartingVertex()->getPosition().subtract(p0);
                if ( PolyhedralBoundedSolidNumericPolicy
                    ::vectorsColinear(p1, p2, numericContext) ) {
                    if ( p1.dotProduct(p2) < 0 ) {
                        PolyhedralBoundedSolidEulerOperators::lkev(
                            solidRef, heStartRef, heStartRef->mirrorHalfEdge());
                        restart = TRUE;
                        break;
                    }
                }
            }
        }
    }

    //- Eliminate rings with a single vertex --------------------------
    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* outerloopheRef;

        // Any loop with edges will do: merging faces can leave the
        // single vertex first in the list
        j = 0;
        while ( j < faceRef->getBoundariesList().size() - 1 &&
                faceRef->getBoundariesList().get(j)->getHalfEdgesList().size() == 1 ) {
            j++;
        }
        outerloopheRef = faceRef->getBoundariesList().get(j)->getBoundaryStartHalfEdge();

        // Backwards, because each ring found is removed from the list
        for ( j = faceRef->getBoundariesList().size() - 1; j >= 0; j-- ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef;

            loopRef = faceRef->getBoundariesList().get(j);
            if ( loopRef == outerloopheRef->getParentLoop() ) {
                continue;
            }
            heRef = loopRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                throw VSDKFatalException(
                    "maximizeFaces: Inconsistent model! Ring without half-edges. Check.");
            }
            if ( heRef->getParentEdge() == 0 ||
                 loopRef->getHalfEdgesList().size() == 1 ) {
                // Kill ring
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in
                /// this function; never deleted here.
                _PolyhedralBoundedSolidVertex* vtodeleteRef;
                vtodeleteRef = heRef->getStartingVertex();
                PolyhedralBoundedSolidEulerOperators::lmekr(solidRef, outerloopheRef, heRef);

                // Kill edge and vertex
                /// BORROW: `outerloopheRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`;
                /// valid in this function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* hejRef;
                hejRef = outerloopheRef;
                do {
                    hejRef = hejRef->next();
                    if ( hejRef == 0 ) {
                        // Loop is not closed!
                        break;
                    }
                    if ( hejRef->getStartingVertex() == vtodeleteRef ) {
                        PolyhedralBoundedSolidEulerOperators::lkev(
                            solidRef, hejRef, hejRef->mirrorHalfEdge());
                        break;
                    }
                } while ( hejRef != outerloopheRef );
            }
        }
    }
    // Here should be a code searching for faces inside faces ...
    remakeEmanatingHalfedgesReferences(solidRef);
}

int PolyhedralBoundedSolidTopologyEditing::weldCoincidentVertices(
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context)
{
    int weldCount;
    BOOLEAN found;
    long int i;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidEdge* edgeRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* v1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* v2Ref;

    weldCount = 0;
    do {
        found = FALSE;
        for ( i = 0; i < solidRef->getEdgesList().size(); i++ ) {
            edgeRef = solidRef->getEdgesList().get(i);
            if ( edgeRef == 0 ||
                 edgeRef->getRightHalf() == 0 ||
                 edgeRef->getLeftHalf() == 0 ||
                 edgeRef->getRightHalf()->getStartingVertex() == 0 ||
                 edgeRef->getLeftHalf()->getStartingVertex() == 0 ) {
                continue;
            }
            v1Ref = edgeRef->getRightHalf()->getStartingVertex();
            v2Ref = edgeRef->getLeftHalf()->getStartingVertex();
            if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                     v1Ref->getPosition(), v2Ref->getPosition(), context) ) {
                PolyhedralBoundedSolidEulerOperators::lkev(
                    solidRef, edgeRef->getRightHalf(), edgeRef->getLeftHalf());
                weldCount++;
                found = TRUE;
                break;
            }
        }
    } while ( found );
    return weldCount;
}
