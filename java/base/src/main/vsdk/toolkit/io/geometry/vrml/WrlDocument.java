package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
A VRML 97 document: its header line and its statements in order (root
nodes, PROTO and EXTERNPROTO declarations, ROUTEs). It owns every node,
prototype and route of the file, including the ones inside PROTO bodies and
field values, and deletes them. It is built whole, by `ReaderWrl` or by an
exporter, and does not change afterwards.
*/
public class WrlDocument {
    private static final String DEFAULT_HEADER = "#VRML V2.0 utf8";

    private String header;

    private ArrayList<WrlStatement> statements;

    private ArrayList<WrlNode> nodes;

    private ArrayList<WrlPrototype> prototypes;

    private ArrayList<WrlRoute> routes;

    /**
    Takes the ownership of every node, prototype and route of the lists.
    @param inHeader the first line; empty for "#VRML V2.0 utf8"
    */
    public WrlDocument(String inHeader, ArrayList<WrlStatement> inStatements, ArrayList<WrlNode> inNodes, ArrayList<WrlPrototype> inPrototypes, ArrayList<WrlRoute> inRoutes)
    {
        this.header = inHeader.isEmpty() ? String.valueOf(DEFAULT_HEADER) : inHeader;
        this.statements = new ArrayList<WrlStatement>(inStatements);
        this.nodes = new ArrayList<WrlNode>(inNodes);
        this.prototypes = new ArrayList<WrlPrototype>(inPrototypes);
        this.routes = new ArrayList<WrlRoute>(inRoutes);
        
    }


    public String getHeader()
    {
        return header;
    }

    public int getStatementCount()
    {
        return (int)(statements.size());
    }

    public WrlStatement getStatement(int index)
    {
        return statements.get(index);
    }

    /**
    Every node of the document, in the order they were completed
    */
    public int getNodeCount()
    {
        return (int)(nodes.size());
    }

    public WrlNode getNode(int index)
    {
        return nodes.get(index);
    }

    public int getPrototypeCount()
    {
        return (int)(prototypes.size());
    }

    public WrlPrototype getPrototype(int index)
    {
        return prototypes.get(index);
    }

    public int getRouteCount()
    {
        return (int)(routes.size());
    }

    public WrlRoute getRoute(int index)
    {
        return routes.get(index);
    }

    /**
    The root nodes: the node statements of the file, in order
    */
    public ArrayList<WrlNode> getRootNodes()
    {
        ArrayList<WrlNode> roots = new ArrayList<WrlNode>();
        for ( int i = 0; i < statements.size(); i++ ) {
            if ( statements.get(i).getKind() == WrlStatementKind.WRL_NODE_STATEMENT ) {
                roots.add(statements.get(i).getNode());
            }
        }
        return roots;
    }

    public static String getDefaultHeader()
    {
        return DEFAULT_HEADER;
    }


}
