#ifndef __PLYHDRL_BNDD_SLD_EDG__
#define __PLYHDRL_BNDD_SLD_EDG__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidEdge : public ArrayLinkable {
private:
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* rightHalfRef;
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* leftHalfRef;
    int id;
    ColorRgb debugColor;

public:
    _PolyhedralBoundedSolidEdge();
    int getEndingVertexId() const;
    int getStartingVertexId() const;

    /**
    @return a description of the node, as Java `toString`
    */
    String toString() const;

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getRightHalf() const { return rightHalfRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setRightHalf(_PolyhedralBoundedSolidHalfEdge *valueRef) { rightHalfRef = valueRef; }
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getLeftHalf() const { return leftHalfRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setLeftHalf(_PolyhedralBoundedSolidHalfEdge *valueRef) { leftHalfRef = valueRef; }
    int getId() const { return id; }
    void setId(int value) { id = value; }
    const ColorRgb &getDebugColor() const { return debugColor; }
    void setDebugColor(const ColorRgb &value) { debugColor = value; }
};

#endif
