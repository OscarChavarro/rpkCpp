#ifndef __VERTEX_CONTEXT__
#define __VERTEX_CONTEXT__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class VertexContext {
  public:
    Vector3Dd p; // Point
    Vector3Dd n; // Normal
    long xid; // Transform id of transform last time the vertex was modified (or created)
    int clock; // Incremented each change -- resettable
    int vertexHandle; // Scene builder vertex last made from this one, -1 when none
    Vector3Dd vertexPoint; // Transformed point of that vertex

    VertexContext();

    VertexContext(const Vector3Dd &inP, const Vector3Dd &inN, long inXid, int inClock, int inVertexHandle);
};

inline
VertexContext::VertexContext() : p(), n(), xid(), clock(), vertexHandle(-1), vertexPoint() {

}

inline
VertexContext::VertexContext(const Vector3Dd &inP, const Vector3Dd &inN, long inXid, int inClock, int inVertexHandle) : p(), n(), xid(), clock(), vertexHandle(), vertexPoint() {
    p = inP;
    n = inN;
    xid = inXid;
    clock = inClock;
    vertexHandle = inVertexHandle;
}

#endif
