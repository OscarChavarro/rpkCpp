package vsdk.toolkit.io.geometry.vrml;


/* ENUM WrlStatementKind: move to WrlStatementKind.java */

enum WrlStatementKind {
    WRL_NODE_STATEMENT,
    WRL_PROTO_STATEMENT,
    WRL_ROUTE_STATEMENT
}

/**
One statement of a VRML file, of a PROTO body or of a node body, in the
order it was written: a node (a root node, or a `USE` of one), a PROTO or
EXTERNPROTO declaration, or a ROUTE. The objects belong to the
`WrlDocument`.
*/
public class WrlStatement {
    private WrlStatementKind kind;

    private WrlNode node;

    private WrlPrototype prototype;

    private WrlRoute route;

    private WrlStatement(WrlStatementKind inKind, WrlNode inNode, WrlPrototype inPrototype, WrlRoute inRoute)
    {
        this.kind = inKind;
        this.node = inNode;
        this.prototype = inPrototype;
        this.route = inRoute;
        
    }

    public WrlStatement()
    {
        this.kind = WrlStatementKind.WRL_NODE_STATEMENT;
        this.node = null;
        this.prototype = null;
        this.route = null;
        
    }

    public static WrlStatement ofNode(WrlNode node)
    {
        return new WrlStatement(WrlStatementKind.WRL_NODE_STATEMENT, node, null, null);
    }

    public static WrlStatement ofPrototype(WrlPrototype prototype)
    {
        return new WrlStatement(WrlStatementKind.WRL_PROTO_STATEMENT, null, prototype, null);
    }

    public static WrlStatement ofRoute(WrlRoute route)
    {
        return new WrlStatement(WrlStatementKind.WRL_ROUTE_STATEMENT, null, null, route);
    }

    public WrlStatementKind getKind()
    {
        return kind;
    }

    public WrlNode getNode()
    {
        return node;
    }

    public WrlPrototype getPrototype()
    {
        return prototype;
    }

    public WrlRoute getRoute()
    {
        return route;
    }
}
