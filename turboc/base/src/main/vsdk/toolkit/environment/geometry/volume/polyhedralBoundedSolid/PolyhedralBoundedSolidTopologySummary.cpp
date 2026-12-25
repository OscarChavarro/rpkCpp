#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/TreeMap.h"
#include "java/util/TreeSet.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/IllegalArgumentException.h"


/// BORROW: `halfEdgeRef`: valid during the call; never deleted here.
/// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
static _PolyhedralBoundedSolidFace* faceOf(_PolyhedralBoundedSolidHalfEdge* halfEdgeRef)
{
    if ( halfEdgeRef == NULL || halfEdgeRef->getParentLoop() == NULL ) {
        return NULL;
    }
    return halfEdgeRef->getParentLoop()->getParentFace();
}

/// BORROW: `halfEdgeRef`: valid during the call; never deleted here.
static void collectVertex(_PolyhedralBoundedSolidHalfEdge* halfEdgeRef,
                   TreeSet<_PolyhedralBoundedSolidVertex*>& vertices)
{
    if ( halfEdgeRef != NULL && halfEdgeRef->getStartingVertex() != NULL ) {
        vertices.add(halfEdgeRef->getStartingVertex());
    }
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
static void collectFaceVertices(_PolyhedralBoundedSolidFace* faceRef,
                         TreeSet<_PolyhedralBoundedSolidVertex*>& vertices)
{
    long i;
    long j;
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        for ( j = 0;
              j < faceRef->getBoundariesList().get(i)->getHalfEdgesList().size();
              j++ ) {
            collectVertex(
                faceRef->getBoundariesList().get(i)->getHalfEdgesList().get(j),
                vertices);
        }
    }
}

static int floorMod(int value, int modulus)
{
    int result = value % modulus;
    return result < 0 ? result + modulus : result;
}

/// BORROW (return): string constant; never deleted by the caller.
static const char* booleanName(BOOLEAN value)
{
    return value ? "true" : "false";
}

class DisjointSet {
private:
    ArrayList<int> parent;
    ArrayList<unsigned char> rank;

public:
    explicit DisjointSet(int size)
        : parent(Collections<int>::nCopies(size, 0)),
          rank(Collections<unsigned char>::nCopies(size, 0))
    {
        for ( int i = 0; i < size; i++ ) {
            parent.get(i) = i;
        }
    }

    int find(int value)
    {
        if ( parent.get(value) != value ) {
            parent.get(value) = find(parent.get(value));
        }
        return parent.get(value);
    }

    void unite(int first, int second)
    {
        int firstRoot = find(first);
        int secondRoot = find(second);
        if ( firstRoot == secondRoot ) {
            return;
        }
        if ( rank.get(firstRoot) < rank.get(secondRoot) ) {
            parent.get(firstRoot) = secondRoot;
        }
        else if ( rank.get(firstRoot) > rank.get(secondRoot) ) {
            parent.get(secondRoot) = firstRoot;
        }
        else {
            parent.get(secondRoot) = firstRoot;
            rank.get(firstRoot)++;
        }
    }
};


//= Shell =================================================================

PolyhedralBoundedSolidTopologySummary::Shell::Shell()
    : faceCount(0), edgeCount(0), vertexCount(0),
      adjustedEulerCharacteristic(0), closed(FALSE),
      closedOrientableEulerCompatible(FALSE)
{
}

PolyhedralBoundedSolidTopologySummary::Shell::Shell(int faceCount,
    int edgeCount, int vertexCount, int adjustedEulerCharacteristic,
    BOOLEAN closed)
    : faceCount(faceCount), edgeCount(edgeCount), vertexCount(vertexCount),
      adjustedEulerCharacteristic(adjustedEulerCharacteristic),
      closed(closed),
      closedOrientableEulerCompatible(closed &&
          adjustedEulerCharacteristic <= 2 &&
          floorMod(adjustedEulerCharacteristic, 2) == 0)
{
}

int PolyhedralBoundedSolidTopologySummary::Shell::getFaceCount() const { return faceCount; }
int PolyhedralBoundedSolidTopologySummary::Shell::getEdgeCount() const { return edgeCount; }
int PolyhedralBoundedSolidTopologySummary::Shell::getVertexCount() const { return vertexCount; }
int PolyhedralBoundedSolidTopologySummary::Shell::getAdjustedEulerCharacteristic() const { return adjustedEulerCharacteristic; }
BOOLEAN PolyhedralBoundedSolidTopologySummary::Shell::isClosed() const { return closed; }
BOOLEAN PolyhedralBoundedSolidTopologySummary::Shell::isClosedOrientableEulerCompatible() const { return closedOrientableEulerCompatible; }

String PolyhedralBoundedSolidTopologySummary::Shell::toString() const
{
    String msg = "Shell{faces=" + Cpp98Support::toString(faceCount) +
        ", edges=" + Cpp98Support::toString(edgeCount) +
        ", vertices=" + Cpp98Support::toString(vertexCount) +
        ", adjustedEuler=" + Cpp98Support::toString(adjustedEulerCharacteristic) +
        ", closed=" + booleanName(closed) +
        ", closedOrientableEulerCompatible=" +
        booleanName(closedOrientableEulerCompatible) + "}";
    return String(msg.c_str());
}

//= Summary ===============================================================

PolyhedralBoundedSolidTopologySummary::PolyhedralBoundedSolidTopologySummary(
    PolyhedralBoundedSolid* solidRef)
{
    faceCount = (int)solidRef->getPolygonsList().size();
    edgeCount = (int)solidRef->getEdgesList().size();
    vertexCount = (int)solidRef->getVerticesList().size();

    TreeMap<_PolyhedralBoundedSolidFace*, int> faceIndexes;
    int i;
    for ( i = 0; i < faceCount; i++ ) {
        faceIndexes.put(solidRef->getPolygonsList().get(i), i);
    }

    DisjointSet components(faceCount);
    int invalidAdjacencies = 0;
    for ( i = 0; i < edgeCount; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
        /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
        const int* leftIndexRef = faceIndexes.get(faceOf(edgeRef->getLeftHalf()));
        /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
        const int* rightIndexRef = faceIndexes.get(faceOf(edgeRef->getRightHalf()));
        if ( leftIndexRef == NULL || rightIndexRef == NULL ) {
            invalidAdjacencies++;
            continue;
        }
        components.unite(*leftIndexRef, *rightIndexRef);
    }
    invalidEdgeAdjacencyCount = invalidAdjacencies;

    // Ordered by component root, as the Java `TreeMap`
    TreeMap<int, ArrayList<_PolyhedralBoundedSolidFace*> > componentFaces;
    int reachedFaces = 0;
    for ( i = 0; i < faceCount; i++ ) {
        int root = components.find(i);
        componentFaces.putIfAbsent(root,
            ArrayList<_PolyhedralBoundedSolidFace*>()).add(
                solidRef->getPolygonsList().get(i));
        reachedFaces++;
    }
    int componentFaceTotal = 0;
    ArrayList<ArrayList<_PolyhedralBoundedSolidFace*> > faceLists =
        componentFaces.values();
    long c;
    for ( c = 0; c < faceLists.size(); c++ ) {
        componentFaceTotal += (int)faceLists.get(c).size();
    }
    everyFaceReachedExactlyOnce =
        (int)faceIndexes.size() == faceCount &&
        reachedFaces == faceCount && componentFaceTotal == faceCount;

    int totalAdjustedFaceTerm = 0;
    for ( c = 0; c < faceLists.size(); c++ ) {
        const ArrayList<_PolyhedralBoundedSolidFace*>& faces =
            faceLists.get(c);
        TreeSet<_PolyhedralBoundedSolidFace*> faceSet;
        long f;
        for ( f = 0; f < faces.size(); f++ ) {
            faceSet.add(faces.get(f));
        }
        TreeSet<_PolyhedralBoundedSolidEdge*> shellEdges;
        TreeSet<_PolyhedralBoundedSolidVertex*> shellVertices;
        int adjustedFaceTerm = 0;
        BOOLEAN closed = TRUE;

        for ( f = 0; f < faces.size(); f++ ) {
            adjustedFaceTerm += 2 - (int)faces.get(f)->getBoundariesList().size();
            collectFaceVertices(faces.get(f), shellVertices);
        }
        totalAdjustedFaceTerm += adjustedFaceTerm;

        for ( i = 0; i < (int)solidRef->getEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidEdge* edgeRef = solidRef->getEdgesList().get(i);
            /// BORROW: result of `faceOf`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidFace* leftFaceRef = faceOf(edgeRef->getLeftHalf());
            /// BORROW: result of `faceOf`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidFace* rightFaceRef = faceOf(edgeRef->getRightHalf());
            BOOLEAN touchesShell = faceSet.contains(leftFaceRef) ||
                faceSet.contains(rightFaceRef);
            if ( !touchesShell ) {
                continue;
            }
            shellEdges.add(edgeRef);
            if ( leftFaceRef == NULL || rightFaceRef == NULL ||
                 !faceSet.contains(leftFaceRef) ||
                 !faceSet.contains(rightFaceRef) ) {
                closed = FALSE;
            }
            collectVertex(edgeRef->getLeftHalf(), shellVertices);
            collectVertex(edgeRef->getRightHalf(), shellVertices);
        }

        int chi = (int)shellVertices.size() - (int)shellEdges.size() +
            adjustedFaceTerm;
        shells.add(Shell((int)faces.size(), (int)shellEdges.size(),
            (int)shellVertices.size(), chi, closed));
    }
    adjustedEulerCharacteristic =
        vertexCount - edgeCount + totalAdjustedFaceTerm;
}

PolyhedralBoundedSolidTopologySummary PolyhedralBoundedSolidTopologySummary::from(
    PolyhedralBoundedSolid* solidRef)
{
    if ( solidRef == NULL ) {
        throw IllegalArgumentException("solid must not be null");
    }
    return PolyhedralBoundedSolidTopologySummary(solidRef);
}

int PolyhedralBoundedSolidTopologySummary::getFaceCount() const { return faceCount; }
int PolyhedralBoundedSolidTopologySummary::getEdgeCount() const { return edgeCount; }
int PolyhedralBoundedSolidTopologySummary::getVertexCount() const { return vertexCount; }
int PolyhedralBoundedSolidTopologySummary::getShellCount() const { return (int)shells.size(); }
int PolyhedralBoundedSolidTopologySummary::getAdjustedEulerCharacteristic() const { return adjustedEulerCharacteristic; }
BOOLEAN PolyhedralBoundedSolidTopologySummary::isEveryFaceReachedExactlyOnce() const { return everyFaceReachedExactlyOnce; }
int PolyhedralBoundedSolidTopologySummary::getInvalidEdgeAdjacencyCount() const { return invalidEdgeAdjacencyCount; }

const ArrayList<PolyhedralBoundedSolidTopologySummary::Shell>&
PolyhedralBoundedSolidTopologySummary::getShells() const
{
    return shells;
}

BOOLEAN PolyhedralBoundedSolidTopologySummary::hasUniversalContradiction() const
{
    if ( !everyFaceReachedExactlyOnce || invalidEdgeAdjacencyCount > 0 ) {
        return TRUE;
    }
    for ( long i = 0; i < shells.size(); i++ ) {
        if ( !shells.get(i).isClosedOrientableEulerCompatible() ) {
            return TRUE;
        }
    }
    return FALSE;
}

String PolyhedralBoundedSolidTopologySummary::toString() const
{
    String perShell = "[";
    for ( long i = 0; i < shells.size(); i++ ) {
        if ( i > 0 ) {
            perShell += ", ";
        }
        perShell += shells.get(i).toString().c_str();
    }
    perShell += "]";
    String msg = "TopologySummary{faces=" + Cpp98Support::toString(faceCount) +
        ", edges=" + Cpp98Support::toString(edgeCount) +
        ", vertices=" + Cpp98Support::toString(vertexCount) +
        ", shells=" + Cpp98Support::toString(shells.size()) +
        ", adjustedEuler=" + Cpp98Support::toString(adjustedEulerCharacteristic) +
        ", everyFaceReachedExactlyOnce=" +
        booleanName(everyFaceReachedExactlyOnce) +
        ", invalidEdgeAdjacencies=" + Cpp98Support::toString(invalidEdgeAdjacencyCount) +
        ", perShell=" + perShell + "}";
    return String(msg.c_str());
}
