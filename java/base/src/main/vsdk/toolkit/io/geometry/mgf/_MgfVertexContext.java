package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
An MGF vertex context ("v"): a point and a normal (zero when it has none).
It also remembers the scene builder vertex last made from it, which is used
again while the vertex and the transform do not change.
*/
public class _MgfVertexContext {
    private Vector3Dd point;
    private Vector3Dd normal;
    private int clock; // Changes since the vertex was last used
    private long transformId; // Transform of the builder vertex
    private int builderVertex; // Scene builder vertex last made from this one, -1 when none
    private Vector3Dd builderPoint; // Transformed point of that vertex

    // The origin with no normal, never used
    public _MgfVertexContext()
    {
        point = new Vector3Dd();
        normal = new Vector3Dd();
        clock = 0;
        transformId = 0;
        builderVertex = -1;
        builderPoint = new Vector3Dd();
    }

    // The default vertex of the "v" entity: the origin with no normal, counted as changed
    public static _MgfVertexContext defaultVertex()
    {
        _MgfVertexContext vertex = new _MgfVertexContext();
        vertex.point = new Vector3Dd(0.0, 0.0, 0.0);
        vertex.normal = new Vector3Dd(0.0, 0.0, 0.0);
        vertex.clock = 1;
        return vertex;
    }

    // This context takes the values of another, as the C++ assignment does
    public void assign(_MgfVertexContext other)
    {
        point = other.point;
        normal = other.normal;
        clock = other.clock;
        transformId = other.transformId;
        builderVertex = other.builderVertex;
        builderPoint = other.builderPoint;
    }

    public Vector3Dd getPoint()
    {
        return point;
    }

    public void setPoint(Vector3Dd value)
    {
        point = value;
        clock++;
    }

    public Vector3Dd getNormal()
    {
        return normal;
    }

    public void setNormal(Vector3Dd value)
    {
        normal = value;
        clock++;
    }

    // Counts a change made by giving the context another value
    public void markChanged()
    {
        clock++;
    }

    public int getClock()
    {
        return clock;
    }

    public long getTransformId()
    {
        return transformId;
    }

    public int getBuilderVertex()
    {
        return builderVertex;
    }

    public Vector3Dd getBuilderPoint()
    {
        return builderPoint;
    }

    public void setBuilderVertex(int handle, Vector3Dd transformedPoint, long inTransformId)
    {
        builderVertex = handle;
        builderPoint = transformedPoint;
        transformId = inTransformId;
    }

    // The vertex has been used: it is unchanged from now on
    public void markUsed()
    {
        clock = 0;
    }
}
