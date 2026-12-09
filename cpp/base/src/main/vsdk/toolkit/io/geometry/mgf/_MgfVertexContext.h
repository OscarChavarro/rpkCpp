#ifndef __MGF_VERTEX_CONTEXT__
#define __MGF_VERTEX_CONTEXT__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
An MGF vertex context ("v"): a point and a normal (zero when it has none).
It also remembers the scene builder vertex last made from it, which is used
again while the vertex and the transform do not change.
*/
class _MgfVertexContext {
  private:
    Vector3Dd point;
    Vector3Dd normal;
    int clock; // Changes since the vertex was last used
    long transformId; // Transform of the builder vertex
    int builderVertex; // Scene builder vertex last made from this one, -1 when none
    Vector3Dd builderPoint; // Transformed point of that vertex

  public:
    // The origin with no normal, never used
    _MgfVertexContext();
    // The default vertex of the "v" entity: the origin with no normal, counted as changed
    static _MgfVertexContext defaultVertex();

    const Vector3Dd &getPoint() const;
    void setPoint(const Vector3Dd &value);
    const Vector3Dd &getNormal() const;
    void setNormal(const Vector3Dd &value);
    // Counts a change made by giving the context another value
    void markChanged();

    int getClock() const;
    long getTransformId() const;
    int getBuilderVertex() const;
    const Vector3Dd &getBuilderPoint() const;
    void setBuilderVertex(int handle, const Vector3Dd &transformedPoint, long inTransformId);
    // The vertex has been used: it is unchanged from now on
    void markUsed();
};

#endif
