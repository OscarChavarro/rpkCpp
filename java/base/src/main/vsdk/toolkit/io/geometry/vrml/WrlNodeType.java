package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
A node type: its name and the declarations of its interface. The 54
built-in types come from `WrlBuiltInNodeTypes`; each PROTO and EXTERNPROTO
defines one more, which knows its prototype. The Script type also accepts
interface declarations inside each node (VRML 97, 6.40).
*/
public class WrlNodeType {
    private String name;

    private ArrayList<WrlFieldDeclaration> declarations;

    private WrlPrototype prototype;

    private boolean script;

    public WrlNodeType(String inName, ArrayList<WrlFieldDeclaration> inDeclarations, WrlPrototype inPrototype, boolean inScript)
    {
        this.name = inName;
        this.declarations = new ArrayList<WrlFieldDeclaration>(inDeclarations);
        this.prototype = inPrototype;
        this.script = inScript;
        
    }

    public String getName()
    {
        return name;
    }

    public int getDeclarationCount()
    {
        return (int)(declarations.size());
    }

    public WrlFieldDeclaration getDeclaration(int index)
    {
        return declarations.get(index);
    }

    /**
    The declaration of that exact name, or nullptr
    */
    public WrlFieldDeclaration findDeclaration(String fieldName)
    {
        return findIn(declarations, fieldName);
    }

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    public WrlFieldDeclaration findEventIn(String eventName)
    {
        return findEventInIn(declarations, eventName);
    }

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    public WrlFieldDeclaration findEventOut(String eventName)
    {
        return findEventOutIn(declarations, eventName);
    }

    /**
    The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    */
    public WrlPrototype getPrototype()
    {
        return prototype;
    }

    public boolean isBuiltIn()
    {
        return prototype == null;
    }

    public boolean isScript()
    {
        return script;
    }

    /**
    The same lookups over any list of declarations
    */
    public static WrlFieldDeclaration findIn(ArrayList<WrlFieldDeclaration> list, String fieldName)
    {
        for ( int i = 0; i < list.size(); i++ ) {
            if ( list.get(i).getName().equals(fieldName) ) {
                return list.get(i);
            }
        }
        return null;
    }

    public static WrlFieldDeclaration findEventInIn(ArrayList<WrlFieldDeclaration> list, String eventName)
    {
        WrlFieldDeclaration declaration = findIn(list, eventName);
        if ( declaration != null && declaration.receivesEvents() ) {
            return declaration;
        }
        if ( eventName.startsWith("set_") ) {
            declaration = findIn(list, eventName.substring(4));
            if ( declaration != null && declaration.getAccess() == WrlFieldAccess.WRL_EXPOSED_FIELD ) {
                return declaration;
            }
        }
        return null;
    }

    public static WrlFieldDeclaration findEventOutIn(ArrayList<WrlFieldDeclaration> list, String eventName)
    {
        WrlFieldDeclaration declaration = findIn(list, eventName);
        if ( declaration != null && declaration.sendsEvents() ) {
            return declaration;
        }
        String suffix = String.valueOf("_changed");
        if ( eventName.endsWith(suffix) && eventName.length() > suffix.length() ) {
            declaration = findIn(list, eventName.substring(0, eventName.length() - suffix.length()));
            if ( declaration != null && declaration.getAccess() == WrlFieldAccess.WRL_EXPOSED_FIELD ) {
                return declaration;
            }
        }
        return null;
    }
}
