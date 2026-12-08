package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
A PROTO (a node type defined by an interface and a body, VRML 97, 4.8) or
an EXTERNPROTO (an interface and the URLs where its PROTO is defined, 4.9).
It owns the node type it defines. The first node of a PROTO body gives the
type of the prototype and is the only one that is drawn.
*/
public class WrlPrototype {
    private WrlNodeType nodeType;

    private boolean external;

    private ArrayList<WrlStatement> body;

    private ArrayList<String> urls;

    private int line;

    private WrlPrototype(String name,
        ArrayList<WrlFieldDeclaration> interfaceDeclarations,
        ArrayList<WrlStatement> inBody, ArrayList<String> inUrls,
        boolean inExternal, int inLine)
    {
        this.nodeType = new WrlNodeType(name, interfaceDeclarations, this, false);
        this.external = inExternal;
        this.body = new ArrayList<WrlStatement>(inBody);
        this.urls = new ArrayList<String>(inUrls);
        this.line = inLine;
    }

    /**
    A PROTO
    */
    public WrlPrototype(String name,
        ArrayList<WrlFieldDeclaration> interfaceDeclarations,
        ArrayList<WrlStatement> inBody, int inLine)
    {
        this(name, interfaceDeclarations, inBody, new ArrayList<String>(),
            false, inLine);
    }

    /**
    An EXTERNPROTO.
    C++ port note: a constructor there; its parameters have the same erasure
    as the ones of the PROTO constructor here
    */
    public static WrlPrototype ofExternal(String name,
        ArrayList<WrlFieldDeclaration> interfaceDeclarations,
        ArrayList<String> inUrls, int inLine)
    {
        return new WrlPrototype(name, interfaceDeclarations,
            new ArrayList<WrlStatement>(), inUrls, true, inLine);
    }

    public String getName()
    {
        return nodeType.getName();
    }

    public WrlNodeType getNodeType()
    {
        return nodeType;
    }

    public boolean isExternal()
    {
        return external;
    }

    public int getLine()
    {
        return line;
    }

    public int getBodyStatementCount()
    {
        return (int)(body.size());
    }

    public WrlStatement getBodyStatement(int index)
    {
        return body.get(index);
    }

    /**
    The first node of the body, or nullptr (always for an EXTERNPROTO)
    */
    public WrlNode getFirstNode()
    {
        for ( int i = 0; i < body.size(); i++ ) {
            if ( body.get(i).getKind() == WrlStatementKind.WRL_NODE_STATEMENT ) {
                return body.get(i).getNode();
            }
        }
        return null;
    }

    public int getUrlCount()
    {
        return (int)(urls.size());
    }

    public String getUrl(int index)
    {
        return urls.get(index);
    }
}
