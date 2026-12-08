package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
A node of a VRML document: its type, the name `DEF` gave it (if any), and
the fields written in its body, in order. Fields not written take the
default of the declaration (`getValue`). A Script node also has its own
interface declarations; any node body may hold PROTO and ROUTE statements
(VRML 97, A.3), kept in order. A node can be the child of several parents
(`USE`): it belongs to the `WrlDocument`, which deletes it.
*/
public class WrlNode {
    private WrlNodeType type;

    private String defName;

    private ArrayList<WrlNodeField> fields;

    private ArrayList<WrlFieldDeclaration> interfaceDeclarations;

    private ArrayList<WrlStatement> statements;

    private int line;

    public WrlNode(WrlNodeType inType, String inDefName, ArrayList<WrlNodeField> inFields, ArrayList<WrlFieldDeclaration> inInterfaceDeclarations, ArrayList<WrlStatement> inStatements, int inLine)
    {
        this.type = inType;
        this.defName = inDefName;
        this.fields = new ArrayList<WrlNodeField>(inFields);
        this.interfaceDeclarations = new ArrayList<WrlFieldDeclaration>(inInterfaceDeclarations);
        this.statements = new ArrayList<WrlStatement>(inStatements);
        this.line = inLine;
        
    }

    public WrlNodeType getType()
    {
        return type;
    }

    public String getTypeName()
    {
        return type.getName();
    }

    public boolean hasDefName()
    {
        return !defName.isEmpty();
    }

    public String getDefName()
    {
        return defName;
    }

    /**
    Line of the type name in the file, 0 for a node not read from text
    */
    public int getLine()
    {
        return line;
    }

    public int getFieldCount()
    {
        return (int)(fields.size());
    }

    public WrlNodeField getField(int index)
    {
        return fields.get(index);
    }

    /**
    The field written with that name (the last one, if written twice), or nullptr
    */
    public WrlNodeField findField(String fieldName)
    {
        for ( int i = fields.size() - 1; i >= 0; i-- ) {
            if ( fields.get(i).getName().equals(fieldName) ) {
                return fields.get(i);
            }
        }
        return null;
    }

    public int getInterfaceDeclarationCount()
    {
        return (int)(interfaceDeclarations.size());
    }

    public WrlFieldDeclaration getInterfaceDeclaration(int index)
    {
        return interfaceDeclarations.get(index);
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
    The declaration of a field of the type or of the node's own interface
    */
    public WrlFieldDeclaration findDeclaration(String fieldName)
    {
        WrlFieldDeclaration declaration = type.findDeclaration(fieldName);
        if ( declaration == null ) {
            declaration = WrlNodeType.findIn(interfaceDeclarations, fieldName);
        }
        return declaration;
    }

    public WrlFieldDeclaration findEventIn(String eventName)
    {
        WrlFieldDeclaration declaration = type.findEventIn(eventName);
        if ( declaration == null ) {
            declaration = WrlNodeType.findEventInIn(interfaceDeclarations, eventName);
        }
        return declaration;
    }

    public WrlFieldDeclaration findEventOut(String eventName)
    {
        WrlFieldDeclaration declaration = type.findEventOut(eventName);
        if ( declaration == null ) {
            declaration = WrlNodeType.findEventOutIn(interfaceDeclarations, eventName);
        }
        return declaration;
    }

    /**
    The value of a field: the one written, or the default of its
    declaration. An unknown value (`isKnown` false) when the field does not
    exist, is `IS`-mapped, or is declared without a value.
    */
    public WrlFieldValue getValue(String fieldName)
    {
        WrlNodeField field = findField(fieldName);
        if ( field != null ) {
            return field.getValue();
        }
        WrlFieldDeclaration declaration = findDeclaration(fieldName);
        if ( declaration != null && declaration.hasValue() && !declaration.isMapped() ) {
            return declaration.getValue();
        }
        return new WrlFieldValue();
    }
}
