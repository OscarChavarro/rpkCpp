package vsdk.toolkit.io.context;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

public class VertexContext {
    public Vector3Dd p; // Point
    public Vector3Dd n; // Normal
    public long xid; // Transform id of transform last time the vertex was modified (or created)
    public int clock; // Incremented each change -- resettable
    public int vertexHandle; // Scene builder vertex last made from this one, -1 when none
    public Vector3Dd vertexPoint; // Transformed point of that vertex

    public VertexContext() {
        p = new Vector3Dd();
        n = new Vector3Dd();
        xid = 0;
        clock = 0;
        vertexHandle = -1;
        vertexPoint = new Vector3Dd();
    }

    public VertexContext(Vector3Dd inP, Vector3Dd inN, long inXid, int inClock, int inVertexHandle) {
        p = new Vector3Dd();
        n = new Vector3Dd();
        xid = 0;
        clock = 0;
        vertexHandle = -1;
        vertexPoint = new Vector3Dd();
        p = inP;
        n = inN;
        xid = inXid;
        clock = inClock;
        vertexHandle = inVertexHandle;
    }

    public void copy(VertexContext source) {
        if (source == null) {
            return;
        }
        p = source.p;
        n = source.n;
        xid = source.xid;
        clock = source.clock;
        vertexHandle = source.vertexHandle;
        vertexPoint = source.vertexPoint;
    }
}
