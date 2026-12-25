#ifndef __PLYHDRL_BNDD_SLD_LP__
#define __PLYHDRL_BNDD_SLD_LP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"
// The half-edge list needs the half-edge class complete (see CircularArrayList)
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidLoop : public ArrayLinkable {
private:
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* parentFaceRef;
    /// ARENA: half-edge of `halfEdgesList`; deleted with this loop.
    _PolyhedralBoundedSolidHalfEdge* boundaryStartHalfEdgeRef;
    /// OWN: elements deleted in the destructor of the loop.
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> halfEdgesList;

public:
    /// ARENA: `parentRef`: face of the solid's `polygonsList`; deleted with the solid.
    explicit _PolyhedralBoundedSolidLoop(_PolyhedralBoundedSolidFace* parentRef);
    ~_PolyhedralBoundedSolidLoop();

    /// ARENA: `heRef`: half-edge of `halfEdgesList`; only taken out: the caller retires it in the
    /// solid or puts it in a loop.
    void unlistHalfEdge(_PolyhedralBoundedSolidHalfEdge* heRef);
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* halfEdgeVertices(int a, int b);
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* firstHalfEdgeAtVertex(int a);
    void revert();


    /**
    @return a description of the node, as Java `toString`
    */
    String toString() const;

    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace *getParentFace() const { return parentFaceRef; }
    /// ARENA: `valueRef`: face of the solid's `polygonsList`; deleted with the solid.
    void setParentFace(_PolyhedralBoundedSolidFace *valueRef) { parentFaceRef = valueRef; }
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getBoundaryStartHalfEdge() const { return boundaryStartHalfEdgeRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setBoundaryStartHalfEdge(_PolyhedralBoundedSolidHalfEdge *valueRef) { boundaryStartHalfEdgeRef = valueRef; }
    const CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> &getHalfEdgesList() const { return halfEdgesList; }
    CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> &getHalfEdgesList() { return halfEdgesList; }
private:
    // Not copyable: declared and not defined
    _PolyhedralBoundedSolidLoop(const _PolyhedralBoundedSolidLoop&);
    _PolyhedralBoundedSolidLoop& operator=(const _PolyhedralBoundedSolidLoop&);
};

#endif
