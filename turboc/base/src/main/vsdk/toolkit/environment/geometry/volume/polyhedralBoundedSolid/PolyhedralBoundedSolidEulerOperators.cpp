//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar> > archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =


#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/statistics/PolyhedralBoundedSolidStatistics.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"


/// BORROW: string constant; never deleted.
static const char* const CLASS_NAME = "PolyhedralBoundedSolidEulerOperators";
/// BORROW: string constant; never deleted.
static const char* const FACE_MESSAGE = "Face ";
/// BORROW: string constant; never deleted.
static const char* const EDGE_MESSAGE = "Edge ";
/// BORROW: string constant; never deleted.
static const char* const NOT_FOUND_MESSAGE = " not found.";
/// BORROW: string constant; never deleted.
static const char* const EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE =
    " - * not found in face ";
/// BORROW: string constant; never deleted.
static const char* const EDGE_NOT_FOUND_IN_FACE_MESSAGE = " not found in face ";
/// BORROW: string constant; never deleted.
static const char* const LRINGMV_MESSAGE = "lringmv";
/// BORROW: string constant; never deleted.
static const char* const ADDHE_MESSAGE = "addhe";
/// BORROW: string constant; never deleted.
static const char* const DOT = ".";

/// BORROW: `methodRef`: valid during the call; never deleted here.
static void report(int level, const char* methodRef, const String& message)
{
    Logger::reportMessage(CLASS_NAME, level, methodRef, message);
}

static String str(int value)
{
    return String(Cpp98Support::toString(value).c_str());
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
/// ARENA: `eRef`: edge of the solid's `edgesList`; deleted with the solid.
/// ARENA: `vRef`: vertex of the solid's `verticesList`; deleted with the solid.
/// ARENA: `whereRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
/// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
static _PolyhedralBoundedSolidHalfEdge* addhe(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidEdge* eRef,
    _PolyhedralBoundedSolidVertex* vRef,
    _PolyhedralBoundedSolidHalfEdge* whereRef,
    int sign)
{
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* heRef;

    (void)solidRef;
    if ( whereRef == 0 ) {
        report(Logger::WARNING, ADDHE_MESSAGE,
            "Cannot create a half-edge because the reference half-edge is null.");
        return 0;
    }
    if ( whereRef->getParentLoop() == 0 ) {
        report(Logger::WARNING, ADDHE_MESSAGE,
            "Cannot create a half-edge because the reference half-edge has no parent loop.");
        return 0;
    }
    if ( eRef == 0 ) {
        report(Logger::WARNING, ADDHE_MESSAGE,
            "Cannot create a half-edge because the target edge is null.");
        return 0;
    }

    if ( whereRef->getParentEdge() == 0 ) {
        heRef = whereRef;
    }
    else {
        heRef = new _PolyhedralBoundedSolidHalfEdge(vRef, whereRef->getParentLoop());
        whereRef->getParentLoop()->getHalfEdgesList().insertBefore(heRef, whereRef);
        heRef->setStartingVertex(vRef);
    }
    heRef->setParentEdge(eRef);
    heRef->setParentLoop(whereRef->getParentLoop());

    if ( sign == PolyhedralBoundedSolid::PLUS ) {
        eRef->setLeftHalf(heRef);
    }
    else {
        eRef->setRightHalf(heRef);
    }

    return heRef;
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
/// ARENA: `he1Ref`, `he2Ref`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
static void splitVertexNeighborhood(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref,
    int vertexId,
    const Vector3Dd& p)
{
    /// BORROW: parameter `he1Ref`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// OWN: handed to list `getVerticesList`, handed to `startingVertexRef`.
    _PolyhedralBoundedSolidVertex* newVertex;
    /// OWN: handed to list `getEdgesList`, handed to `parentEdgeRef`.
    _PolyhedralBoundedSolidEdge* newEdge;

    if ( vertexId > solidRef->getMaxVertexId() ) solidRef->setMaxVertexId(vertexId);

    newEdge = new _PolyhedralBoundedSolidEdge();
    solidRef->getEdgesList().add(newEdge);
    newVertex = new _PolyhedralBoundedSolidVertex(p, vertexId);
    solidRef->getVerticesList().add(newVertex);

    //-----------------------------------------------------------------
    heRef = he1Ref;
    while ( heRef != he2Ref ) {
        heRef->setStartingVertex(newVertex);
        heRef = (heRef->mirrorHalfEdge())->next();
    }

    //-----------------------------------------------------------------
    addhe(solidRef, newEdge, newVertex, he2Ref, PolyhedralBoundedSolid::PLUS);
    addhe(solidRef, newEdge, he2Ref->getStartingVertex(), he1Ref, PolyhedralBoundedSolid::MINUS);

    //-----------------------------------------------------------------
    newVertex->setEmanatingHalfEdge(he2Ref->previous());
    he2Ref->getStartingVertex()->setEmanatingHalfEdge(he2Ref);
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
/// ARENA: `heRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
static void insertLineDrawingEdge(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* heRef,
    int vertexId,
    const Vector3Dd& p)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* oldVertexRef;
    /// OWN: handed to list `getVerticesList`, handed to `startingVertexRef`.
    _PolyhedralBoundedSolidVertex* newVertex;
    /// OWN: handed to list `getEdgesList`, handed to `parentEdgeRef`.
    _PolyhedralBoundedSolidEdge* newEdge;

    if ( vertexId > solidRef->getMaxVertexId() ) solidRef->setMaxVertexId(vertexId);

    newEdge = new _PolyhedralBoundedSolidEdge();
    solidRef->getEdgesList().add(newEdge);
    newVertex = new _PolyhedralBoundedSolidVertex(p, vertexId);
    solidRef->getVerticesList().add(newVertex);
    oldVertexRef = heRef->getStartingVertex();

    addhe(solidRef, newEdge, oldVertexRef, heRef, PolyhedralBoundedSolid::PLUS);
    addhe(solidRef, newEdge, newVertex, heRef, PolyhedralBoundedSolid::MINUS);

    newVertex->setEmanatingHalfEdge(heRef->previous());
    oldVertexRef->setEmanatingHalfEdge(heRef);
}

static BOOLEAN failLringmv(const String& message)
{
    PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
    report(Logger::WARNING, LRINGMV_MESSAGE, message);
    return FALSE;
}

/// BORROW: `loopRef`, `destinationFaceRef`: valid during the call; never deleted here.
/// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
static _PolyhedralBoundedSolidFace* validateLringmvInput(
    _PolyhedralBoundedSolidLoop* loopRef,
    _PolyhedralBoundedSolidFace* destinationFaceRef)
{
    if ( loopRef == 0 || destinationFaceRef == 0 ) {
        failLringmv("Null input loop or destination face.");
        return 0;
    }

    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* sourceFaceRef = loopRef->getParentFace();
    if ( sourceFaceRef == 0 ) {
        failLringmv("Given loop does not have a parent face.");
        return 0;
    }
    if ( sourceFaceRef->getParentSolid() != destinationFaceRef->getParentSolid() ) {
        failLringmv("Loop move across different solids is not supported.");
        return 0;
    }
    return sourceFaceRef;
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
/// ARENA: `loopRef`: loop of the `boundariesList` of its face; deleted with the solid.
static void promoteLoopAsOuter(
    _PolyhedralBoundedSolidFace* faceRef,
    _PolyhedralBoundedSolidLoop* loopRef)
{
    long numberOfLoops = faceRef->getBoundariesList().size();
    if ( numberOfLoops <= 0 || faceRef->getBoundariesList().get(0) == loopRef ) {
        return;
    }
    faceRef->getBoundariesList().swapElements(loopRef, faceRef->getBoundariesList().get(0));
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
/// ARENA: `loopRef`: loop of the `boundariesList` of its face; deleted with the solid.
static BOOLEAN demoteLoopAsInner(
    _PolyhedralBoundedSolidFace* faceRef,
    _PolyhedralBoundedSolidLoop* loopRef)
{
    long numberOfLoops = faceRef->getBoundariesList().size();
    if ( numberOfLoops <= 1 ) {
        return failLringmv("Cannot mark the only boundary loop as inner.");
    }
    if ( faceRef->getBoundariesList().get(0) != loopRef ) {
        return TRUE;
    }
    faceRef->getBoundariesList().swapElements(loopRef, faceRef->getBoundariesList().get(1));
    return TRUE;
}

/// ARENA: `loopRef`: loop of the `boundariesList` of its face; deleted with the solid.
/// BORROW: `faceRef`: valid during the call; never deleted here.
static BOOLEAN reorderLoopInSameFace(
    _PolyhedralBoundedSolidLoop* loopRef,
    _PolyhedralBoundedSolidFace* faceRef,
    BOOLEAN setAsOuterLoop)
{
    if ( !faceRef->getBoundariesList().locateWindowAtElem(loopRef) ) {
        return failLringmv(
            "Given loop was not found in its parent face boundaries.");
    }
    if ( setAsOuterLoop ) {
        promoteLoopAsOuter(faceRef, loopRef);
        return TRUE;
    }
    return demoteLoopAsInner(faceRef, loopRef);
}

/// ARENA: `loopRef`: loop of the `boundariesList` of its face; deleted with the solid.
/// BORROW: `sourceFaceRef`: valid during the call; never deleted here.
/// ARENA: `destinationFaceRef`: face of the solid's `polygonsList`; deleted with the solid.
static BOOLEAN moveLoopAcrossFaces(
    _PolyhedralBoundedSolidLoop* loopRef,
    _PolyhedralBoundedSolidFace* sourceFaceRef,
    _PolyhedralBoundedSolidFace* destinationFaceRef,
    BOOLEAN setAsOuterLoop)
{
    if ( sourceFaceRef->getBoundariesList().size() <= 1 ) {
        return failLringmv("Cannot move the only boundary loop of a face.");
    }
    if ( !setAsOuterLoop && destinationFaceRef->getBoundariesList().size() <= 0 ) {
        return failLringmv(
            "Cannot insert an inner loop into a face without outer loop.");
    }
    if ( !sourceFaceRef->getBoundariesList().locateWindowAtElem(loopRef) ) {
        return failLringmv(
            "Given loop was not found in source face boundaries.");
    }

    sourceFaceRef->getBoundariesList().removeElemAtWindow();
    loopRef->setParentFace(destinationFaceRef);

    if ( setAsOuterLoop ) {
        destinationFaceRef->getBoundariesList().push(loopRef);
    }
    else {
        destinationFaceRef->getBoundariesList().add(loopRef);
    }
    return TRUE;
}


//= LOW LEVEL EULER OPERATIONS ====================================

/**
mvfs: MakeVertexFaceSolid, as described in sections [MANT1988].9.2.2,
[MANT1988].11.3.1 and [MANT1988].11.5.1, following the structure of sample
program [MANT1988].11.5.
*/
void PolyhedralBoundedSolidEulerOperators::mvfs(PolyhedralBoundedSolid* solidRef, const Vector3Dd& p, int vertexId, int faceId)
{
    /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`.
    _PolyhedralBoundedSolidFace* newFace;
    /// OWN: handed to `parentLoopRef`.
    _PolyhedralBoundedSolidLoop* newLoop;
    /// OWN: handed to list `getHalfEdgesList`, handed to `boundaryStartHalfEdgeRef`, handed to
    /// `emanatingHalfEdgeRef`.
    _PolyhedralBoundedSolidHalfEdge* newHalfEdge;
    /// OWN: handed to list `getVerticesList`, handed to `startingVertexRef`.
    _PolyhedralBoundedSolidVertex* newVertex;

    if ( vertexId > solidRef->getMaxVertexId() ) solidRef->setMaxVertexId(vertexId);
    if ( faceId > solidRef->getMaxFaceId() ) solidRef->setMaxFaceId(faceId);

    newFace = new _PolyhedralBoundedSolidFace(solidRef, faceId);
    solidRef->getPolygonsList().add(newFace);
    newLoop = new _PolyhedralBoundedSolidLoop(newFace);
    newVertex = new _PolyhedralBoundedSolidVertex(p, vertexId);
    solidRef->getVerticesList().add(newVertex);
    newHalfEdge = new _PolyhedralBoundedSolidHalfEdge(newVertex, newLoop);
    newLoop->getHalfEdgesList().add(newHalfEdge);
    newLoop->setBoundaryStartHalfEdge(newHalfEdge);
    // The lone vertex of an empty loop points at the loop's edge-less
    // half-edge, so every vertex has a live emanating half-edge.
    newVertex->setEmanatingHalfEdge(newHalfEdge);
}

/**
kvfs: KillVertexFaceSolid, inverse of mvfs, as described in sections
[MANT1988].9.2.2 and [MANT1988].11.5.1. The solid must be the skeletal one.
*/
void PolyhedralBoundedSolidEulerOperators::kvfs(PolyhedralBoundedSolid* solidRef)
{
    if ( solidRef->getPolygonsList().size() != 1 ) {
        throw VSDKFatalException(
            "kvfs: Not skeletal solid, not having exactly one loop!");
    }
    if ( solidRef->getEdgesList().size() != 0 ) {
        throw VSDKFatalException(
            "kvfs: Not skeletal solid, having some edges!");
    }
    if ( solidRef->getVerticesList().size() != 1 ) {
        throw VSDKFatalException(
            "kvfs: Not skeletal solid, not having exactly one vertex !");
    }
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* killedFaceRef = solidRef->getPolygonsList().get(0);
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* killedVertexRef = solidRef->getVerticesList().get(0);
    solidRef->getPolygonsList().remove(0L);
    solidRef->getVerticesList().remove(0L);
    // C++ port: the solid keeps the unlinked nodes (Java leaves them to
    // its garbage collector)
    long i;
    for ( i = 0; i < killedFaceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = killedFaceRef->getBoundariesList().get(i);
        long j;
        for ( j = 0; j < loopRef->getHalfEdgesList().size(); j++ ) {
            solidRef->retireHalfEdge(loopRef->getHalfEdgesList().get(j));
        }
        solidRef->retireLoop(loopRef);
    }
    solidRef->retireFace(killedFaceRef);
    solidRef->retireVertex(killedVertexRef);
}

/**
lmev: low level make edge vertex (vertex splitting operation), as described
in sections [MANT1988].9.2.3, [MANT1988].11.3.2 and [MANT1988].11.5.1 and
following sample program [MANT1988].11.6. When `he1Ref` and `he2Ref` are the same
half-edge, the line-drawing strut is created.
*/
void PolyhedralBoundedSolidEulerOperators::lmev(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref,
    int vertexId,
    const Vector3Dd& p)
{
    PolyhedralBoundedSolidStatistics::recordLmevCall();
    if ( he1Ref == 0 || he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordInvalidHalfEdgeInputCase();
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmev", "Calling with empty half-edge!");
        return;
    }
    if ( he1Ref->getStartingVertex() != he2Ref->getStartingVertex() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        throw VSDKFatalException(
            "lmev: Half-edges not starting at the same vertex. Not supported case!");
    }
    if ( he1Ref == he2Ref ) {
        PolyhedralBoundedSolidStatistics::recordHe1EqualsHe2Case();
        insertLineDrawingEdge(solidRef, he1Ref, vertexId, p);
        return;
    }
    splitVertexNeighborhood(solidRef, he1Ref, he2Ref, vertexId, p);
}

/**
lkev: low level kill edge vertex (vertex joining operation), inverse of
lmev, as described in sections [MANT1988].9.2.3, [MANT1988].11.3.4 and
[MANT1988].11.5.1. Answer to problem [MANT1988].11.3, borrowed from
[.wMANT2008].
*/
void PolyhedralBoundedSolidEulerOperators::lkev(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref)
{
    PolyhedralBoundedSolidStatistics::recordLkevCall();
    //-----------------------------------------------------------------
    if ( he1Ref == 0 || he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordInvalidHalfEdgeInputCase();
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lkev",
            "Two half-edges are needed for this Euler operator two work!");
        return;
    }
    if ( he1Ref->getParentEdge() == 0 || he1Ref->getParentEdge() != he2Ref->getParentEdge() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lkev",
            "Given half-edges must be the two halves of one edge!");
        return;
    }
    if ( he1Ref == he2Ref ) {
        PolyhedralBoundedSolidStatistics::recordHe1EqualsHe2Case();
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lkev",
            "Given half-edges must be different!");
        return;
    }

    //-----------------------------------------------------------------
    // Answer borrowed from [.wMANT2008]
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he2nextRef;

    heRef = he2Ref->next();
    while ( heRef != he1Ref ) {
        heRef->setStartingVertex(he2Ref->getStartingVertex());
        heRef = heRef->mirrorHalfEdge()->next();
    }

    // The surviving vertex must keep a live emanating half-edge
    // (defect E-05): he1.next() starts at he2's vertex; when that is he2
    // itself (strut seen from the other side) use he2.next() instead.
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1nextRef;
    he1nextRef = he1Ref->next();
    he2nextRef = he2Ref->next();
    he1Ref->getParentLoop()->unlistHalfEdge(he1Ref);
    he2Ref->getParentLoop()->unlistHalfEdge(he2Ref);
    if ( he1nextRef != he1Ref && he1nextRef != he2Ref ) {
        he2Ref->getStartingVertex()->setEmanatingHalfEdge(he1nextRef);
    }
    else if ( he2nextRef != he1Ref && he2nextRef != he2Ref ) {
        he2Ref->getStartingVertex()->setEmanatingHalfEdge(he2nextRef);
    }
    else {
        // Loop becomes empty; he2 survives below as its edge-less
        // half-edge.
        he2Ref->getStartingVertex()->setEmanatingHalfEdge(he2Ref);
    }

    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidEdge* killedEdgeRef = he1Ref->getParentEdge();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* killedVertexRef = he1Ref->getStartingVertex();
    solidRef->getEdgesList().locateWindowAtElem(he1Ref->getParentEdge());
    solidRef->getEdgesList().removeElemAtWindow();
    solidRef->getVerticesList().locateWindowAtElem(he1Ref->getStartingVertex());
    solidRef->getVerticesList().removeElemAtWindow();

    BOOLEAN he2Survives = FALSE;
    if ( he2Ref->getParentLoop()->getHalfEdgesList().size() <= 0 ) {
        he2Ref->setParentEdge(0);
        he2Ref->getParentLoop()->getHalfEdgesList().add(he2Ref);
        he2Ref->getParentLoop()->setBoundaryStartHalfEdge(he2Ref);
        he2Survives = TRUE;
    }
    // C++ port: the solid keeps the unlinked nodes (Java leaves them to
    // its garbage collector)
    solidRef->retireHalfEdge(he1Ref);
    if ( !he2Survives ) {
        solidRef->retireHalfEdge(he2Ref);
    }
    solidRef->retireEdge(killedEdgeRef);
    solidRef->retireVertex(killedVertexRef);
}

/**
lkef: Low Level Kill Edge Face, inverse of lmef. Removes the edge of `he1Ref`
and `he2Ref` and joins their two faces; `he2.parentLoop.parentFace` is removed.
*/
void PolyhedralBoundedSolidEulerOperators::lkef(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref)
{
    PolyhedralBoundedSolidStatistics::recordLkefCall();
    if ( he1Ref->getParentEdge() != he2Ref->getParentEdge() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        throw VSDKFatalException(
            "lkef: Given half-edges must lie over the same edge. Operation aborted.");
    }
    if ( he1Ref->getParentLoop()->getParentFace() == he2Ref->getParentLoop()->getParentFace() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        throw VSDKFatalException(
            "lkef: Given half-edges must belong to different faces. Operation aborted.");
    }

    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidEdge* edgeToBeKilledRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* loopToBeKilledRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidFace* faceToBeKilledRef;
    /// BORROW: `heRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidHalfEdge* halfEdgePivotRef;

    halfEdgePivotRef = he1Ref->next();
    /// BORROW: `halfEdgePivotRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1nextBeforeKillRef = halfEdgePivotRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he2nextBeforeKillRef = he2Ref->next();
    edgeToBeKilledRef = he1Ref->getParentEdge();
    loopToBeKilledRef = he2Ref->getParentLoop();
    faceToBeKilledRef = loopToBeKilledRef->getParentFace();

    ArrayList<_PolyhedralBoundedSolidHalfEdge*> migratedHalfEdges;

    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, element of `migratedHalfEdges`;
    /// valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    heRef = he2Ref->next();
    long maxTraversal = he2Ref->getParentLoop()->getHalfEdgesList().size() + 1;
    long traversed = 0;
    while ( heRef != he2Ref ) {
        if ( heRef == 0 || traversed > maxTraversal ) {
            PolyhedralBoundedSolidStatistics::recordConsistencyWarningCase();
            report(Logger::WARNING, "lkef",
                "Detected inconsistent next-chain; falling back to halfEdgesList order.");
            migratedHalfEdges.clear();
            long idx;
            for ( idx = 0; idx < he2Ref->getParentLoop()->getHalfEdgesList().size(); idx++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* candidateRef;
                candidateRef = he2Ref->getParentLoop()->getHalfEdgesList().get(idx);
                if ( candidateRef != he2Ref ) {
                    migratedHalfEdges.add(candidateRef);
                }
            }
            break;
        }
        migratedHalfEdges.add(heRef);
        heRef = heRef->next();
        traversed++;
    }

    he1Ref->getParentLoop()->unlistHalfEdge(he1Ref);
    he2Ref->getParentLoop()->unlistHalfEdge(he2Ref);
    solidRef->getEdgesList().locateWindowAtElem(edgeToBeKilledRef);
    solidRef->getEdgesList().removeElemAtWindow();

    faceToBeKilledRef->getBoundariesList().locateWindowAtElem(loopToBeKilledRef);
    faceToBeKilledRef->getBoundariesList().removeElemAtWindow();
    solidRef->getPolygonsList().locateWindowAtElem(faceToBeKilledRef);
    solidRef->getPolygonsList().removeElemAtWindow();

    long i;
    for ( i = migratedHalfEdges.size() - 1; i >= 0; i-- ) {
        heRef = migratedHalfEdges.get(i);
        heRef->setParentLoop(he1Ref->getParentLoop());
        he1Ref->getParentLoop()->getHalfEdgesList().insertBefore(heRef, halfEdgePivotRef);
        halfEdgePivotRef = heRef;
    }

    // If the killed face had additional loops (inner rings), transfer them
    // to the surviving face so their half-edges remain reachable.
    while ( faceToBeKilledRef->getBoundariesList().size() > 0 ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* orphanedLoopRef;
        orphanedLoopRef = faceToBeKilledRef->getBoundariesList().get(0);
        orphanedLoopRef->setParentFace(he1Ref->getParentLoop()->getParentFace());
        faceToBeKilledRef->getBoundariesList().remove(0L);
        he1Ref->getParentLoop()->getParentFace()->getBoundariesList().add(orphanedLoopRef);
    }

    // Redirect vertex back-pointers away from the killed half-edges:
    // he2.next() starts at he1's vertex and he1.next() at he2's.
    if ( he1Ref->getStartingVertex()->getEmanatingHalfEdge() == he1Ref ||
         he1Ref->getStartingVertex()->getEmanatingHalfEdge() == he2Ref ) {
        he1Ref->getStartingVertex()->setEmanatingHalfEdge(he2nextBeforeKillRef);
    }
    if ( he2Ref->getStartingVertex()->getEmanatingHalfEdge() == he1Ref ||
         he2Ref->getStartingVertex()->getEmanatingHalfEdge() == he2Ref ) {
        he2Ref->getStartingVertex()->setEmanatingHalfEdge(he1nextBeforeKillRef);
    }
    // C++ port: the solid keeps the unlinked nodes (Java leaves them to
    // its garbage collector)
    solidRef->retireHalfEdge(he1Ref);
    solidRef->retireHalfEdge(he2Ref);
    solidRef->retireEdge(edgeToBeKilledRef);
    solidRef->retireLoop(loopToBeKilledRef);
    solidRef->retireFace(faceToBeKilledRef);
}

/**
lmef: low level make edge face (face splitting operator), as described in
sections [MANT1988].9.2.3, [MANT1988].11.3.3 and [MANT1988].11.5.1 and
following sample program [MANT1988].11.7. `he1Ref` ends in the new face.
*/
_PolyhedralBoundedSolidFace* PolyhedralBoundedSolidEulerOperators::lmef(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref,
    int newFaceId)
{
    PolyhedralBoundedSolidStatistics::recordLmefCall();
    /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`, returned to the caller.
    _PolyhedralBoundedSolidFace* newFace;
    /// OWN: handed to `parentLoopRef`.
    _PolyhedralBoundedSolidLoop* newLoop;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* oldLoopRef;
    /// OWN: handed to list `getEdgesList`, handed to `parentEdgeRef`.
    _PolyhedralBoundedSolidEdge* newEdge;
    /// BORROW: parameter `he1Ref`, result of `_PolyhedralBoundedSolidHalfEdge::next`, element of
    /// `migratedHalfEdges`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* nhe1Ref;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* nhe2Ref;

    if ( he1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordInvalidHalfEdgeInputCase();
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmef",
            "Cannot split face because first half-edge is null.");
        return 0;
    }
    if ( he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordInvalidHalfEdgeInputCase();
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmef",
            "Cannot split face because second half-edge is null.");
        return 0;
    }
    if ( he1Ref->getParentLoop() == 0 || he2Ref->getParentLoop() == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmef",
            "Cannot split face because one input half-edge has no parent loop.");
        return 0;
    }
    if ( he1Ref->getStartingVertex() == 0 || he2Ref->getStartingVertex() == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmef",
            "Cannot split face because one input half-edge has null starting vertex.");
        return 0;
    }
    if ( he1Ref->getParentLoop() != he2Ref->getParentLoop() ) {
        // [MANT1988] Sec. 11.3.3 precondition (defect E-06): rejected
        // before any change to the solid.
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmef",
            "Cannot split face because the half-edges belong to different loops.");
        return 0;
    }

    if ( newFaceId > solidRef->getMaxFaceId() ) solidRef->setMaxFaceId(newFaceId);

    if ( he1Ref == he2Ref ) {
        return lmefCircularFace(solidRef, he1Ref, newFaceId);
    }

    newFace = new _PolyhedralBoundedSolidFace(solidRef, newFaceId);
    solidRef->getPolygonsList().add(newFace);
    oldLoopRef = he1Ref->getParentLoop();
    newLoop = new _PolyhedralBoundedSolidLoop(newFace);
    newEdge = new _PolyhedralBoundedSolidEdge();
    solidRef->getEdgesList().add(newEdge);

    ArrayList<_PolyhedralBoundedSolidHalfEdge*> migratedHalfEdges;

    heRef = he1Ref;
    while ( heRef != he2Ref ) {
        migratedHalfEdges.add(heRef);
        heRef = heRef->next();
        if ( heRef == he1Ref ) break;
    }

    long i;
    for ( i = 0; i < migratedHalfEdges.size(); i++ ) {
        heRef = migratedHalfEdges.get(i);
        heRef->setParentLoop(newLoop);
        oldLoopRef->unlistHalfEdge(heRef);
        newLoop->getHalfEdgesList().add(heRef);
    }

    nhe1Ref = addhe(solidRef, newEdge, he2Ref->getStartingVertex(), he1Ref, PolyhedralBoundedSolid::MINUS);
    nhe2Ref = addhe(solidRef, newEdge, he1Ref->getStartingVertex(), he2Ref, PolyhedralBoundedSolid::PLUS);
    if ( nhe1Ref == 0 || nhe2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmef",
            "Cannot split face because one generated half-edge is null.");
        return 0;
    }

    newLoop->setBoundaryStartHalfEdge(nhe1Ref);
    he2Ref->getParentLoop()->setBoundaryStartHalfEdge(nhe2Ref);

    return newFace;
}

/**
`lmef(he, he)`: the "circular" face of Program 11.7 (defect E-04). The new
edge starts and ends at `he.startingVertex`; one half lies alone in the
new face's loop, the other is inserted before `heRef` in the old loop. When
`heRef` is the edge-less half-edge of an empty loop it becomes the new
face's half-edge, as `addhe` reuses it in the book.
*/
_PolyhedralBoundedSolidFace* PolyhedralBoundedSolidEulerOperators::lmefCircularFace(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* heRef,
    int newFaceId)
{
    /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`, returned to the caller.
    _PolyhedralBoundedSolidFace* newFace;
    /// OWN: handed to `parentLoopRef`.
    _PolyhedralBoundedSolidLoop* newLoop;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* oldLoopRef;
    /// OWN: handed to list `getEdgesList`, handed to `parentEdgeRef`.
    _PolyhedralBoundedSolidEdge* newEdge;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* nhe1Ref;
    /// OWN: handed to list `getHalfEdgesList`, handed to `leftHalfRef`, handed to
    /// `boundaryStartHalfEdgeRef`.
    _PolyhedralBoundedSolidHalfEdge* nhe2;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* vRef;

    oldLoopRef = heRef->getParentLoop();
    vRef = heRef->getStartingVertex();
    newFace = new _PolyhedralBoundedSolidFace(solidRef, newFaceId);
    solidRef->getPolygonsList().add(newFace);
    newLoop = new _PolyhedralBoundedSolidLoop(newFace);
    newEdge = new _PolyhedralBoundedSolidEdge();
    solidRef->getEdgesList().add(newEdge);

    if ( heRef->getParentEdge() == 0 ) {
        oldLoopRef->unlistHalfEdge(heRef);
        nhe1Ref = heRef;
        nhe1Ref->setParentLoop(newLoop);
        newLoop->getHalfEdgesList().add(nhe1Ref);
        nhe2 = new _PolyhedralBoundedSolidHalfEdge(vRef, oldLoopRef);
        oldLoopRef->getHalfEdgesList().add(nhe2);
    }
    else {
        nhe1Ref = new _PolyhedralBoundedSolidHalfEdge(vRef, newLoop);
        newLoop->getHalfEdgesList().add(nhe1Ref);
        nhe2 = new _PolyhedralBoundedSolidHalfEdge(vRef, oldLoopRef);
        oldLoopRef->getHalfEdgesList().insertBefore(nhe2, heRef);
    }
    nhe1Ref->setParentEdge(newEdge);
    nhe2->setParentEdge(newEdge);
    newEdge->setRightHalf(nhe1Ref);
    newEdge->setLeftHalf(nhe2);
    newLoop->setBoundaryStartHalfEdge(nhe1Ref);
    oldLoopRef->setBoundaryStartHalfEdge(nhe2);
    vRef->setEmanatingHalfEdge(nhe2);
    return newFace;
}

/**
lkemr: low level kill edge make ring (loop splitting operator), as
described in sections [MANT1988].9.2.3 and [MANT1988].11.3.4, following
sample program [MANT1988].11.8.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::lkemr(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref)
{
    PolyhedralBoundedSolidStatistics::recordLkemrCall();
    //-----------------------------------------------------------------
    if ( he1Ref == 0 || he2Ref == 0 || he1Ref == he2Ref ||
         he1Ref->getParentEdge() == 0 || he1Ref->getParentEdge() != he2Ref->getParentEdge() ||
         he1Ref->getParentLoop() != he2Ref->getParentLoop() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lkemr",
            String("Given half-edges must be the two halves of one edge in one loop. ")
            + "Operation aborted.");
        return FALSE;
    }

    //-----------------------------------------------------------------
    // Following Program 11.8: the loop he1, R, he2, O (R and O being the
    // half-edges strictly between he1 and he2, and between he2 and he1)
    // becomes the old loop {he1, O} and the new ring {he2, R}; then the
    // two halves of the bridge are deleted. A component that ends up
    // without half-edges keeps its bridge half as the edge-less
    // half-edge of an empty loop (the book's delhe), so both "one
    // resulting loop empty" cases of Sec. 11.3.4 are handled (defect
    // E-02). Every vertex keeps a live emanating half-edge (E-03).
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, element of `ring`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// OWN: handed to `parentLoopRef`.
    _PolyhedralBoundedSolidLoop* newLoop;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* oldLoopRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentEdge`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidEdge* killedEdgeRef;
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> ring;
    long i;

    oldLoopRef = he1Ref->getParentLoop();
    killedEdgeRef = he1Ref->getParentEdge();
    for ( heRef = he1Ref->next(); heRef != he2Ref; heRef = heRef->next() ) {
        ring.add(heRef);
    }
    newLoop = new _PolyhedralBoundedSolidLoop(oldLoopRef->getParentFace());

    for ( i = 0; i < ring.size(); i++ ) {
        heRef = ring.get(i);
        oldLoopRef->getHalfEdgesList().locateWindowAtElem(heRef);
        oldLoopRef->getHalfEdgesList().removeElemAtWindow();
        newLoop->getHalfEdgesList().add(heRef);
        heRef->setParentLoop(newLoop);
    }

    // he2 always leaves the old loop.
    oldLoopRef->getHalfEdgesList().locateWindowAtElem(he2Ref);
    oldLoopRef->getHalfEdgesList().removeElemAtWindow();
    if ( ring.isEmpty() ) {
        he2Ref->setParentEdge(0);
        he2Ref->setParentLoop(newLoop);
        newLoop->getHalfEdgesList().add(he2Ref);
    }
    newLoop->setBoundaryStartHalfEdge(newLoop->getHalfEdgesList().get(0));
    he2Ref->getStartingVertex()->setEmanatingHalfEdge(newLoop->getBoundaryStartHalfEdge());

    BOOLEAN he1Survives = TRUE;
    if ( oldLoopRef->getHalfEdgesList().size() <= 1 ) {
        // Only he1 is left: it becomes the edge-less half-edge.
        he1Ref->setParentEdge(0);
        oldLoopRef->setBoundaryStartHalfEdge(he1Ref);
        he1Ref->getStartingVertex()->setEmanatingHalfEdge(he1Ref);
    }
    else {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* he1nextRef = he1Ref->next();
        oldLoopRef->getHalfEdgesList().locateWindowAtElem(he1Ref);
        oldLoopRef->getHalfEdgesList().removeElemAtWindow();
        oldLoopRef->setBoundaryStartHalfEdge(he1nextRef);
        he1Ref->getStartingVertex()->setEmanatingHalfEdge(he1nextRef);
        he1Survives = FALSE;
    }

    solidRef->getEdgesList().locateWindowAtElem(killedEdgeRef);
    solidRef->getEdgesList().removeElemAtWindow();
    // C++ port: the solid keeps the unlinked nodes (Java leaves them to
    // its garbage collector)
    if ( !he1Survives ) {
        solidRef->retireHalfEdge(he1Ref);
    }
    if ( !ring.isEmpty() ) {
        solidRef->retireHalfEdge(he2Ref);
    }
    solidRef->retireEdge(killedEdgeRef);
    return TRUE;
}

/**
lkfmrh: low level kill face make ring hole in same shell, from exercise
[MANT1988].11.5 and section [MANT1988].11.5.1. `face2Ref` must be simple.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::lkfmrh(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* face1Ref,
    _PolyhedralBoundedSolidFace* face2Ref)
{
    if ( face1Ref == 0 || face2Ref == 0 || face1Ref == face2Ref ||
         face1Ref->getParentSolid() != solidRef || face2Ref->getParentSolid() != solidRef ) {
        report(Logger::WARNING, "lkfmrh",
            "Faces must be two distinct faces of the given solid!");
        return FALSE;
    }
    if ( face2Ref->getBoundariesList().size() > 1 ) {
        report(Logger::WARNING, "lkfmrh",
            "Internal face to form new loop must have just one boundary!");
        return FALSE;
    }

    /// OWN: handed to `parentLoopRef`.
    _PolyhedralBoundedSolidLoop* newLoop;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* oldLoopRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    long i;

    oldLoopRef = face2Ref->getBoundariesList().get(0);
    newLoop = new _PolyhedralBoundedSolidLoop(face1Ref);

    for ( i = 0; i < oldLoopRef->getHalfEdgesList().size(); i++ ) {
        heRef = oldLoopRef->getHalfEdgesList().get(i);
        heRef->setParentLoop(newLoop);
        newLoop->getHalfEdgesList().add(heRef);
    }
    newLoop->setBoundaryStartHalfEdge(newLoop->getHalfEdgesList().get(0));

    solidRef->getPolygonsList().locateWindowAtElem(face2Ref);
    solidRef->getPolygonsList().removeElemAtWindow();
    // C++ port: the solid keeps the unlinked nodes (Java leaves them to
    // its garbage collector)
    solidRef->retireLoop(oldLoopRef);
    solidRef->retireFace(face2Ref);
    return TRUE;
}

/**
lmfkrh: low level make face kill ring hole, inverse of lkfmrh, from
exercise [MANT1988].11.5 and section [MANT1988].11.5.1.
*/
_PolyhedralBoundedSolidFace* PolyhedralBoundedSolidEulerOperators::lmfkrh(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidLoop* lRef,
    int newFaceId)
{
    /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`, returned to the caller.
    _PolyhedralBoundedSolidFace* newFace;
    newFace = new _PolyhedralBoundedSolidFace(solidRef, newFaceId);
    solidRef->getPolygonsList().add(newFace);

    if ( newFaceId > solidRef->getMaxFaceId() ) solidRef->setMaxFaceId(newFaceId);

    lRef->getParentFace()->getBoundariesList().locateWindowAtElem(lRef);
    lRef->getParentFace()->getBoundariesList().removeElemAtWindow();
    lRef->setParentFace(newFace);
    newFace->getBoundariesList().add(lRef);

    return newFace;
}

/**
lkimrh: naming alias of lkfmrh for the [MANT1988].11.5 operator family.
*/
void PolyhedralBoundedSolidEulerOperators::lkimrh(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidFace* face1Ref,
    _PolyhedralBoundedSolidFace* face2Ref)
{
    lkfmrh(solidRef, face1Ref, face2Ref);
}

/**
lmikrh: naming alias of lmfkrh for the [MANT1988].11.5 operator family.
*/
_PolyhedralBoundedSolidFace* PolyhedralBoundedSolidEulerOperators::lmikrh(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidLoop* lRef,
    int newFaceId)
{
    return lmfkrh(solidRef, lRef, newFaceId);
}

/**
lringmv moves the loop `lRef` from its parent face to `toFaceRef`, as inner loop
or as outer loop following `setAsOuterLoop`. It is an addendum to lmef, not
an Euler operator, following section [MANT1988].11.5.1.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::lringmv(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidLoop* lRef,
    _PolyhedralBoundedSolidFace* toFaceRef,
    BOOLEAN setAsOuterLoop)
{
    PolyhedralBoundedSolidStatistics::recordLringmvCall();
    (void)solidRef;
    /// BORROW: result of `validateLringmvInput`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fromFaceRef = validateLringmvInput(lRef, toFaceRef);
    if ( fromFaceRef == 0 ) {
        return FALSE;
    }
    if ( fromFaceRef == toFaceRef ) {
        return reorderLoopInSameFace(lRef, toFaceRef, setAsOuterLoop);
    }
    return moveLoopAcrossFaces(lRef, fromFaceRef, toFaceRef, setAsOuterLoop);
}

/**
lmekr: low level make edge kill ring, inverse of lkemr. Answer to exercise
[MANT1988].11.4, with the signature from section [MANT1988].11.5.1.
*/
void PolyhedralBoundedSolidEulerOperators::lmekr(
    PolyhedralBoundedSolid* solidRef,
    _PolyhedralBoundedSolidHalfEdge* he1Ref,
    _PolyhedralBoundedSolidHalfEdge* he2Ref)
{
    PolyhedralBoundedSolidStatistics::recordLmekrCall();
    //-----------------------------------------------------------------
    if ( he1Ref->getParentLoop() == he2Ref->getParentLoop() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmekr",
            "Given half-edges are on the same loop. Operation aborted.");
        return;
    }
    if ( he1Ref->getParentLoop()->getParentFace() != he2Ref->getParentLoop()->getParentFace() ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "lmekr",
            "Given half-edges are not on the same face. Operation aborted.");
        return;
    }

    //-----------------------------------------------------------------
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> migratedHalfEdges;
    /// BORROW: parameter `he2Ref`, result of `_PolyhedralBoundedSolidHalfEdge::next`, element of
    /// `migratedHalfEdges`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getParentLoop`; valid in this function;
    /// never deleted here.
    _PolyhedralBoundedSolidLoop* ringToKillRef;

    ringToKillRef = he2Ref->getParentLoop();

    heRef = he2Ref;
    do {
        migratedHalfEdges.add(heRef);
        heRef = heRef->next();
    } while ( heRef != he2Ref );

    //-----------------------------------------------------------------
    long i;

    // The loop of `he2` is the one removed. When it is the outer loop of
    // the face (`he1` is on a ring and `he2` on the outer boundary), the
    // merged loop is the outer boundary from now on and must take its
    // place. It used to stay where the ring of `he1` was, and whatever
    // other ring came first in the list was taken for the outer loop
    // (plan-stage11 Phase F).
    BOOLEAN killsOuterLoop =
        ringToKillRef->getParentFace()->getBoundariesList().get(0) == ringToKillRef;

    ringToKillRef->getHalfEdgesList().clear();
    ringToKillRef->getParentFace()->getBoundariesList().locateWindowAtElem(ringToKillRef);
    ringToKillRef->getParentFace()->getBoundariesList().removeElemAtWindow();
    // C++ port: the solid keeps the unlinked nodes (Java leaves them to
    // its garbage collector)
    solidRef->retireLoop(ringToKillRef);
    if ( killsOuterLoop ) {
        promoteLoopAsOuter(he1Ref->getParentLoop()->getParentFace(), he1Ref->getParentLoop());
    }

    //-----------------------------------------------------------------
    /// OWN: handed to list `getEdgesList`, handed to `parentEdgeRef`.
    _PolyhedralBoundedSolidEdge* newEdge;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* v1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* v2Ref;

    v1Ref = he1Ref->getStartingVertex();
    v2Ref = he2Ref->getStartingVertex();

    newEdge = new _PolyhedralBoundedSolidEdge();
    solidRef->getEdgesList().add(newEdge);

    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* heLastRef;

    heLastRef = addhe(solidRef, newEdge, v2Ref, he1Ref, PolyhedralBoundedSolid::MINUS);
    newEdge->setRightHalf(addhe(solidRef, newEdge, v1Ref, heLastRef, PolyhedralBoundedSolid::MINUS));
    newEdge->setLeftHalf(heLastRef);

    // Alas! This rare condition of not adding a migrated half edges
    // list of size 1 is to avoid adding an 0-length half-edge with no
    // parent edge and no mirror edge when loop is of size 1 vertex.
    for ( i = 0;
          i < migratedHalfEdges.size() && migratedHalfEdges.size() > 1;
          i++ ) {
        heRef = migratedHalfEdges.get(i);
        heRef->setParentLoop(he1Ref->getParentLoop());
        he1Ref->getParentLoop()->getHalfEdgesList().insertBefore(heRef, heLastRef);
    }
    if ( migratedHalfEdges.size() == 1 ) {
        // The solid keeps the unlinked node
        solidRef->retireHalfEdge(he2Ref);
    }
    // heLast starts at v2 and is always in the merged loop; a lone ring
    // vertex had its edge-less half-edge dropped above (defect E-03).
    v2Ref->setEmanatingHalfEdge(heLastRef);
}

//= HIGH LEVEL EULER OPERATIONS ===================================

/**
smev: "Strut" or line-drawing "Simplified" version of mev operator.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::smev(
    PolyhedralBoundedSolid* solidRef, int f1, int v1, int v4, const Vector3Dd& p)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1Ref;

    oldFace1Ref = solidRef->findFace(f1);
    if ( oldFace1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mev", FACE_MESSAGE + str(f1) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    he1Ref = oldFace1Ref->findHalfEdge(v1);
    if ( he1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mev",
            EDGE_MESSAGE + str(v1) + EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE +
            str(f1) + DOT);
        return FALSE;
    }
    lmev(solidRef, he1Ref, he1Ref, v4, p);
    return TRUE;
}

/**
mev: (high level version) make edge vertex (vertex splitting operation).
Edges from `v1` -> `v2` (inclusive) to `v1` -> `v3` (exclusive) become
adjacent to the new vertex `v4`.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::mev(
    PolyhedralBoundedSolid* solidRef, int f1, int f2,
    int v1, int v2, int v3, int v4, const Vector3Dd& p)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace1Ref;
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace2Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he2Ref;

    oldFace1Ref = solidRef->findFace(f1);
    if ( oldFace1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mev", FACE_MESSAGE + str(f1) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    oldFace2Ref = solidRef->findFace(f2);
    if ( oldFace2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mev", FACE_MESSAGE + str(f2) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    he1Ref = oldFace1Ref->findHalfEdge(v1, v2);
    if ( he1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mev",
            EDGE_MESSAGE + str(v1) + " - " + str(v2) +
            EDGE_NOT_FOUND_IN_FACE_MESSAGE + str(f1) + DOT);
        return FALSE;
    }
    he2Ref = oldFace2Ref->findHalfEdge(v1, v3);
    if ( he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mev",
            EDGE_MESSAGE + str(v1) + " - " + str(v3) +
            EDGE_NOT_FOUND_IN_FACE_MESSAGE + str(f2) + DOT);
        return FALSE;
    }
    lmev(solidRef, he1Ref, he2Ref, v4, p);
    return TRUE;
}

/**
smef: simplified version of mef operator.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::smef(
    PolyhedralBoundedSolid* solidRef, int f1, int v1, int v3, int newFaceId)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he2Ref;

    oldFace1Ref = solidRef->findFace(f1);
    if ( oldFace1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "smef", FACE_MESSAGE + str(f1) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    he1Ref = oldFace1Ref->findHalfEdge(v1);
    if ( he1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "smef",
            EDGE_MESSAGE + str(v1) + EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE +
            str(f1) + DOT);
        return FALSE;
    }
    he2Ref = oldFace1Ref->findHalfEdge(v3);
    if ( he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "smef",
            EDGE_MESSAGE + str(v3) + EDGE_NOT_FOUND_IN_FACE_WILDCARD_MESSAGE +
            str(f1) + DOT);
        return FALSE;
    }
    return lmef(solidRef, he1Ref, he2Ref, newFaceId) != NULL;
}

/**
mef: (high level version) make edge face (face splitting operation).
Executes a lmef in half-edges `v1`-`v2`, `v3`-`v4` of faces `f1` and `f2`.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::mef(
    PolyhedralBoundedSolid* solidRef, int f1, int f2,
    int v1, int v2, int v3, int v4, int newFaceId)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace1Ref;
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace2Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he2Ref;

    oldFace1Ref = solidRef->findFace(f1);
    if ( oldFace1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mef", FACE_MESSAGE + str(f1) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    oldFace2Ref = solidRef->findFace(f2);
    if ( oldFace2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mef", FACE_MESSAGE + str(f2) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    he1Ref = oldFace1Ref->findHalfEdge(v1, v2);
    if ( he1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mef",
            EDGE_MESSAGE + str(v1) + " - " + str(v2) +
            EDGE_NOT_FOUND_IN_FACE_MESSAGE + str(f1) + DOT);
        return FALSE;
    }
    he2Ref = oldFace2Ref->findHalfEdge(v3, v4);
    if ( he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "mef",
            EDGE_MESSAGE + str(v3) + " - " + str(v4) +
            EDGE_NOT_FOUND_IN_FACE_MESSAGE + str(f2) + DOT);
        return FALSE;
    }
    return lmef(solidRef, he1Ref, he2Ref, newFaceId) != NULL;
}

/**
kemr: (high level version) kill edge make ring (loop splitting operation).
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::kemr(
    PolyhedralBoundedSolid* solidRef, int f1, int f2,
    int v1, int v2, int v3, int v4)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace1Ref;
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace2Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he1Ref;
    /// BORROW: result of `_PolyhedralBoundedSolidFace::findHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* he2Ref;

    oldFace1Ref = solidRef->findFace(f1);
    if ( oldFace1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "kemr", FACE_MESSAGE + str(f1) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    oldFace2Ref = solidRef->findFace(f2);
    if ( oldFace2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "kemr", FACE_MESSAGE + str(f2) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    he1Ref = oldFace1Ref->findHalfEdge(v1, v2);
    if ( he1Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "kemr",
            EDGE_MESSAGE + str(v1) + " - " + str(v2) +
            EDGE_NOT_FOUND_IN_FACE_MESSAGE + str(f1) + DOT);
        return FALSE;
    }
    he2Ref = oldFace2Ref->findHalfEdge(v3, v4);
    if ( he2Ref == 0 ) {
        PolyhedralBoundedSolidStatistics::recordOperationFailureCase();
        report(Logger::WARNING, "kemr",
            EDGE_MESSAGE + str(v3) + " - " + str(v4) +
            EDGE_NOT_FOUND_IN_FACE_MESSAGE + str(f2) + DOT);
        return FALSE;
    }
    return lkemr(solidRef, he1Ref, he2Ref);
}

/**
kfmrh: (high level version) KillFaceMakeRingHole, for the same-shell case
of section [MANT1988].9.2.4.
*/
BOOLEAN PolyhedralBoundedSolidEulerOperators::kfmrh(PolyhedralBoundedSolid* solidRef, int f1, int f2)
{
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace1Ref;
    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* oldFace2Ref;

    oldFace1Ref = solidRef->findFace(f1);
    if ( oldFace1Ref == 0 ) {
        report(Logger::WARNING, "kfmrh", FACE_MESSAGE + str(f1) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    oldFace2Ref = solidRef->findFace(f2);
    if ( oldFace2Ref == 0 ) {
        report(Logger::WARNING, "kfmrh", FACE_MESSAGE + str(f2) + NOT_FOUND_MESSAGE);
        return FALSE;
    }
    return lkfmrh(solidRef, oldFace1Ref, oldFace2Ref);
}
