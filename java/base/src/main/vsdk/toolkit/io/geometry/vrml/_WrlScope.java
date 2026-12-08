//= _WrlScope ================================================================
//= Helpers ===================================================================
//= _WrlParser ================================================================
//= Statements ================================================================
//= Values ====================================================================

package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import java.util.HashMap;

/**
A name scope of VRML 97 (4.4.3): the file, or one PROTO body. It holds the
DEF names and the PROTO types declared in it, and inside a PROTO body the
interface that IS refers to.
*/
public class _WrlScope {
    private HashMap<String, WrlNode> names;

    private HashMap<String, WrlNodeType> types;

    private ArrayList<WrlFieldDeclaration> interfaceDeclarations;

    public _WrlScope(ArrayList<WrlFieldDeclaration> inInterfaceDeclarations)
    {
        this.names = new HashMap<String, WrlNode>();
        this.types = new HashMap<String, WrlNodeType>();
        this.interfaceDeclarations = inInterfaceDeclarations;
        
    }

    public void define(String name, WrlNode node)
    {
        names.put(name, node);
    }

    public WrlNode findName(String name)
    {
        WrlNode node = names.get(name);
        return node == null ? null : node;
    }

    public void declareType(WrlNodeType type)
    {
        types.put(type.getName(), type);
    }

    public WrlNodeType findType(String name)
    {
        WrlNodeType type = types.get(name);
        return type == null ? null : type;
    }

    public ArrayList<WrlFieldDeclaration> getInterfaceDeclarations()
    {
        return interfaceDeclarations;
    }
}
