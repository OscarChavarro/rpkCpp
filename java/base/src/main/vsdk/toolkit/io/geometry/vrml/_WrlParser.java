//= _WrlScope ================================================================
//= Helpers ===================================================================
//= _WrlParser ================================================================
//= Statements ================================================================
//= Values ====================================================================

package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import vsdk.toolkit.io.PersistenceElement;

/**
Recursive descent parser of the VRML 97 grammar (Annex A), directed by the
declared types of the fields. Problems become diagnostics: unknown nodes and
fields, undefined names and wrong IS or ROUTE types are reported and
skipped; malformed values and structure stop the parse.
*/
public class _WrlParser {
    private _WrlTokenizer tokenizer;

    private ArrayList<WrlDiagnostic> diagnostics;

    private boolean failed;

    private ArrayList<WrlNode> nodes;

    private ArrayList<WrlPrototype> prototypes;

    private ArrayList<WrlRoute> routes;

    private ArrayList<_WrlScope> scopes;

    private void report(WrlDiagnosticSeverity severity, int line, String message)
    {
        if ( diagnostics != null ) {
            diagnostics.add(new WrlDiagnostic(severity, line, message));
        }
    }

    private void fail(int line, String message)
    {
        if ( !failed ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, message);
        }
        failed = true;
    }

    private void failAt(_WrlToken token, String expected)
    {
        if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_ERROR ) {
            fail(token.getLine(), token.getText());
        } else {
            fail(token.getLine(), expected + ", found " + describe(token));
        }
    }

    private boolean expect(String symbol, String context)
    {
        _WrlToken token = tokenizer.next();
        if ( token.is(symbol) ) {
            return true;
        }
        failAt(token, String.valueOf("\"") + symbol + "\" expected " + context);
        return false;
    }

    private boolean expectWord(String[] word, String what)
    {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_WORD ) {
            word[0] = token.getText();
            return true;
        }
        failAt(token, String.valueOf(what) + " expected");
        return false;
    }

    private WrlNodeType findType(String name)
    {
        for ( int i = scopes.size() - 1; i >= 0; i-- ) {
            WrlNodeType type = scopes.get(i).findType(name);
            if ( type != null ) {
                return type;
            }
        }
        return WrlBuiltInNodeTypes.find(name);
    }

    private _WrlScope currentScope()
    {
        return scopes.get(scopes.size() - 1);
    }

    private void parseStatements(ArrayList<WrlStatement> statements, boolean inProtoBody)
    {
        while ( !failed ) {
            _WrlToken token = tokenizer.peek();
            if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_END ) {
                if ( inProtoBody ) {
                    fail(token.getLine(), String.valueOf("end of file inside a PROTO body"));
                }
                return;
            }
            if ( token.is("}") ) {
                if ( !inProtoBody ) {
                    fail(token.getLine(), String.valueOf("unexpected \"}\""));
                }
                return;
            }
            parseStatement(statements);
        }
    }

    private void parseStatement(ArrayList<WrlStatement> statements)
    {
        _WrlToken token = tokenizer.peek();
        if ( token.is("PROTO") ) {
            tokenizer.next();
            parseProto(token.getLine(), statements);
        } else if ( token.is("EXTERNPROTO") ) {
            tokenizer.next();
            parseExternProto(token.getLine(), statements);
        } else if ( token.is("ROUTE") ) {
            tokenizer.next();
            parseRoute(token.getLine(), statements);
        } else {
            WrlNode[] node = {null};
            if ( parseNodeStatement(node) && node[0] != null ) {
                statements.add(WrlStatement.ofNode(node[0]));
            }
        }
    }

    /**
    `node`, `DEF name node` or `USE name`. *node is nullptr (and true is
    returned) for a node that was reported and skipped
    */
    private boolean parseNodeStatement(WrlNode[] node)
    {
        node[0] = null;
        _WrlToken token = tokenizer.next();
        if ( token.is("DEF") ) {
            String[] name = {""};
            if ( !expectWord(name, "a name after DEF") ) {
                return false;
            }
            _WrlToken typeToken = tokenizer.next();
            if ( !parseNode(name[0], typeToken, node) ) {
                return false;
            }
            if ( node[0] != null ) {
                currentScope().define(name[0], node[0]);
            }
            return true;
        }
        if ( token.is("USE") ) {
            String[] name = {""};
            if ( !expectWord(name, "a name after USE") ) {
                return false;
            }
            node[0] = currentScope().findName(name[0]);
            if ( node[0] == null ) {
                report(WrlDiagnosticSeverity.WRL_ERROR, token.getLine(), String.valueOf("USE of the undefined name ") + name[0]);
            }
            return true;
        }
        return parseNode("", token, node);
    }

    private boolean parseNode(String defName, _WrlToken typeToken, WrlNode[] node)
    {
        node[0] = null;
        if ( typeToken.getKind() != _WrlTokenKind.WRL_TOKEN_WORD || typeToken.is("NULL") || typeToken.is("IS") ) {
            failAt(typeToken, String.valueOf("a node expected"));
            return false;
        }
        WrlNodeType type = findType(typeToken.getText());
        if ( !expect("{", "after the node type") ) {
            return false;
        }
        if ( type == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, typeToken.getLine(), String.valueOf("unknown node type ") + typeToken.getText());
            skipBlock("{", "}");
            return !failed;
        }

        ArrayList<WrlNodeField> fields = new ArrayList<WrlNodeField>();
        ArrayList<WrlFieldDeclaration> interfaceDeclarations = new ArrayList<WrlFieldDeclaration>();
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();
        while ( !failed ) {
            _WrlToken token = tokenizer.peek();
            if ( token.is("}") ) {
                tokenizer.next();
                break;
            }
            if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_END ) {
                fail(token.getLine(), String.valueOf("end of file inside the node ") + type.getName());
                break;
            }
            parseNodeBodyElement(type, fields, interfaceDeclarations, statements);
        }
        if ( failed ) {
            return false;
        }
        WrlNode created = new WrlNode(type, defName, fields, interfaceDeclarations, statements,
            typeToken.getLine());
        nodes.add(created);
        node[0] = created;
        return true;
    }

    private void parseNodeBodyElement(WrlNodeType type, ArrayList<WrlNodeField> fields, ArrayList<WrlFieldDeclaration> interfaceDeclarations, ArrayList<WrlStatement> statements)
    {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() != _WrlTokenKind.WRL_TOKEN_WORD ) {
            failAt(token, String.valueOf("a field of ") + type.getName() + " expected");
            return;
        }
        if ( token.is("PROTO") ) {
            parseProto(token.getLine(), statements);
            return;
        }
        if ( token.is("EXTERNPROTO") ) {
            parseExternProto(token.getLine(), statements);
            return;
        }
        if ( token.is("ROUTE") ) {
            parseRoute(token.getLine(), statements);
            return;
        }
        WrlFieldAccess[] access = {null};
        if ( type.isScript() && accessFromName(token.getText(), access) ) {
            parseDeclaration(token, interfaceDeclarations, true, true, false);
            return;
        }

        String name = token.getText();
        WrlFieldDeclaration declaration = type.findDeclaration(name);
        if ( declaration == null ) {
            declaration = WrlNodeType.findIn(interfaceDeclarations, name);
        }
        if ( tokenizer.peek().is("IS") ) {
            tokenizer.next();
            String[] target = {""};
            if ( !expectWord(target, "an interface name after IS") ) {
                return;
            }
            if ( declaration == null ) {
                declaration = type.findEventIn(name);
            }
            if ( declaration == null ) {
                declaration = type.findEventOut(name);
            }
            if ( declaration == null ) {
                report(WrlDiagnosticSeverity.WRL_ERROR, token.getLine(), type.getName() + " has no field or event " + name);
            } else if ( checkIsTarget(declaration, name, token.getLine(), target[0]) ) {
                fields.add(new WrlNodeField(name, target[0]));
            }
            return;
        }
        if ( declaration == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, token.getLine(), type.getName() + " has no field " + name);
            skipValue();
            return;
        }
        if ( !declaration.holdsValue() ) {
            fail(token.getLine(), String.valueOf(WrlFieldDeclaration.getAccessName(declaration.getAccess())) +
                " " + name + " of " + type.getName() + " can not have a value");
            return;
        }
        WrlFieldValue[] value = {new WrlFieldValue()};
        if ( !parseValue(declaration.getType(), value) ) {
            return;
        }
        for ( int i = 0; i < fields.size(); i++ ) {
            if ( fields.get(i).getName().equals(name) ) {
                report(WrlDiagnosticSeverity.WRL_WARNING, token.getLine(), String.valueOf("field ") + name +
                    " is written twice; the last value is used");
                break;
            }
        }
        fields.add(new WrlNodeField(name, value[0]));
    }

    /**
    One interface declaration, its access keyword already read: `field type
    name value`, `eventIn type name`, and in a Script inside a PROTO body
    `... IS name`
    */
    private boolean parseDeclaration(_WrlToken accessToken, ArrayList<WrlFieldDeclaration> declarations, boolean withValues, boolean mayMap, boolean exposedAllowed)
    {
        WrlFieldAccess[] accessOut = {null};
        if ( accessToken.getKind() != _WrlTokenKind.WRL_TOKEN_WORD || !accessFromName(accessToken.getText(), accessOut) ) {
            failAt(accessToken, String.valueOf("field, exposedField, eventIn or eventOut expected"));
            return false;
        }
        WrlFieldAccess access = accessOut[0];
        if ( access == WrlFieldAccess.WRL_EXPOSED_FIELD && !exposedAllowed ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, accessToken.getLine(), String.valueOf("a Script can not declare an exposedField"));
        }
        String[] typeName = {""};
        String[] name = {""};
        if ( !expectWord(typeName, "a field type") ) {
            return false;
        }
        WrlFieldTypeId type = WrlFieldType.fromName(typeName[0]);
        if ( type == WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE ) {
            fail(accessToken.getLine(), String.valueOf("unknown field type ") + typeName[0]);
            return false;
        }
        if ( !expectWord(name, "a field name") ) {
            return false;
        }
        if ( WrlNodeType.findIn(declarations, name[0]) != null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, accessToken.getLine(), String.valueOf("the interface declares ") + name[0] + " twice");
        }
        if ( mayMap && tokenizer.peek().is("IS") ) {
            tokenizer.next();
            String[] target = {""};
            if ( !expectWord(target, "an interface name after IS") ) {
                return false;
            }
            WrlFieldDeclaration inner = new WrlFieldDeclaration(access, type, name[0], false, new WrlFieldValue(), "");
            if ( checkIsTarget(inner, name[0], accessToken.getLine(), target[0]) ) {
                declarations.add(new WrlFieldDeclaration(access, type, name[0], false, new WrlFieldValue(), target[0]));
            }
            return !failed;
        }
        WrlFieldValue[] value = {new WrlFieldValue()};
        boolean hasValue = false;
        if ( withValues && (access == WrlFieldAccess.WRL_FIELD || access == WrlFieldAccess.WRL_EXPOSED_FIELD) ) {
            if ( !parseValue(type, value) ) {
                return false;
            }
            hasValue = true;
        }
        declarations.add(new WrlFieldDeclaration(access, type, name[0], hasValue, value[0], ""));
        return true;
    }

    /**
    VRML 97, 4.8.3: the interface declares the target, with the same type and a compatible access
    */
    private boolean checkIsTarget(WrlFieldDeclaration inner, String innerName, int line, String target)
    {
        ArrayList<WrlFieldDeclaration> interfaceDeclarations =
            currentScope().getInterfaceDeclarations();
        if ( interfaceDeclarations == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("IS outside a PROTO body"));
            return false;
        }
        WrlFieldDeclaration outer = WrlNodeType.findIn(interfaceDeclarations, target);
        if ( outer == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("IS refers to ") + target +
                ", which the PROTO interface does not declare");
            return false;
        }
        if ( outer.getType() != inner.getType() ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("IS maps ") + WrlFieldType.getName(inner.getType()) + " " +
                innerName + " to the " + WrlFieldType.getName(outer.getType()) + " " +
                WrlFieldDeclaration.getAccessName(outer.getAccess()) + " " + target);
            return false;
        }
        if ( !isMappable(inner.getAccess(), outer.getAccess()) ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("IS can not map the ") +
                WrlFieldDeclaration.getAccessName(inner.getAccess()) + " " + innerName + " to the " +
                WrlFieldDeclaration.getAccessName(outer.getAccess()) + " " + target);
            return false;
        }
        return true;
    }

    private void parseProto(int line, ArrayList<WrlStatement> statements)
    {
        String[] name = {""};
        if ( !expectWord(name, "a PROTO name") || !expect("[", "after the PROTO name") ) {
            return;
        }
        ArrayList<WrlFieldDeclaration> declarations = new ArrayList<WrlFieldDeclaration>();
        while ( !failed && !tokenizer.peek().is("]") ) {
            _WrlToken access = tokenizer.next();
            parseDeclaration(access, declarations, true, false, true);
        }
        if ( failed || !expect("]", "at the end of the PROTO interface") ||
             !expect("{", "at the start of the PROTO body") ) {
            return;
        }
        _WrlScope scope = new _WrlScope(declarations);
        scopes.add(scope);
        ArrayList<WrlStatement> body = new ArrayList<WrlStatement>();
        parseStatements(body, true);
        scopes.remove(scopes.size() - 1);
        if ( failed || !expect("}", "at the end of the PROTO body") ) {
            return;
        }
        boolean hasNode = false;
        for ( int i = 0; i < body.size(); i++ ) {
            if ( body.get(i).getKind() == WrlStatementKind.WRL_NODE_STATEMENT ) {
                hasNode = true;
            }
        }
        if ( !hasNode ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("the PROTO ") + name[0] + " has no node in its body");
        }
        WrlPrototype prototype = new WrlPrototype(name[0], declarations, body, line);
        prototypes.add(prototype);
        currentScope().declareType(prototype.getNodeType());
        statements.add(WrlStatement.ofPrototype(prototype));
    }

    private void parseExternProto(int line, ArrayList<WrlStatement> statements)
    {
        String[] name = {""};
        if ( !expectWord(name, "an EXTERNPROTO name") || !expect("[", "after the EXTERNPROTO name") ) {
            return;
        }
        ArrayList<WrlFieldDeclaration> declarations = new ArrayList<WrlFieldDeclaration>();
        while ( !failed && !tokenizer.peek().is("]") ) {
            _WrlToken access = tokenizer.next();
            parseDeclaration(access, declarations, false, false, true);
        }
        if ( failed || !expect("]", "at the end of the EXTERNPROTO interface") ) {
            return;
        }
        WrlFieldValue[] urls = {new WrlFieldValue()};
        if ( !parseValue(WrlFieldTypeId.WRL_MFSTRING, urls) ) {
            return;
        }
        ArrayList<String> urlList = new ArrayList<String>();
        for ( int i = 0; i < urls[0].getStringCount(); i++ ) {
            urlList.add(urls[0].getString(i));
        }
        WrlPrototype prototype = WrlPrototype.ofExternal(name[0], declarations, urlList, line);
        prototypes.add(prototype);
        currentScope().declareType(prototype.getNodeType());
        statements.add(WrlStatement.ofPrototype(prototype));
    }

    private void parseRoute(int line, ArrayList<WrlStatement> statements)
    {
        String[] fromName = {""};
        String[] fromEvent = {""};
        String[] toName = {""};
        String[] toEvent = {""};
        if ( !expectWord(fromName, "a node name after ROUTE") || !expect(".", "after the node name") ||
             !expectWord(fromEvent, "an eventOut name") || !expect("TO", "in the ROUTE") ||
             !expectWord(toName, "a node name after TO") || !expect(".", "after the node name") ||
             !expectWord(toEvent, "an eventIn name") ) {
            return;
        }
        WrlNode from = currentScope().findName(fromName[0]);
        WrlNode to = currentScope().findName(toName[0]);
        if ( from == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("ROUTE from the undefined node ") + fromName[0]);
        }
        if ( to == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("ROUTE to the undefined node ") + toName[0]);
        }
        if ( from == null || to == null ) {
            return;
        }
        WrlFieldDeclaration out = from.findEventOut(fromEvent[0]);
        WrlFieldDeclaration in = to.findEventIn(toEvent[0]);
        if ( out == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("ROUTE from ") + fromName[0] + "." + fromEvent[0] +
                ", which is not an eventOut of " + from.getTypeName());
        }
        if ( in == null ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("ROUTE to ") + toName[0] + "." + toEvent[0] +
                ", which is not an eventIn of " + to.getTypeName());
        }
        if ( out == null || in == null ) {
            return;
        }
        if ( out.getType() != in.getType() ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, line, String.valueOf("ROUTE from ") + WrlFieldType.getName(out.getType()) +
                " to " + WrlFieldType.getName(in.getType()));
            return;
        }
        WrlRoute route = new WrlRoute(from, fromEvent[0], to, toEvent[0], line);
        routes.add(route);
        statements.add(WrlStatement.ofRoute(route));
    }

    private boolean parseValue(WrlFieldTypeId type, WrlFieldValue[] value)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        ArrayList<String> strings = new ArrayList<String>();
        ArrayList<WrlNode> nodeList = new ArrayList<WrlNode>();
        if ( WrlFieldType.isMultiple(type) ) {
            WrlFieldTypeId single = WrlFieldType.getSingleType(type);
            if ( tokenizer.peek().is("[") ) {
                tokenizer.next();
                while ( !failed && !tokenizer.peek().is("]") ) {
                    if ( tokenizer.peek().getKind() == _WrlTokenKind.WRL_TOKEN_END ) {
                        fail(tokenizer.peek().getLine(), String.valueOf("end of file inside a list of values"));
                        return false;
                    }
                    if ( !parseSingle(single, numbers, strings, nodeList, true) ) {
                        return false;
                    }
                }
                if ( failed ) {
                    return false;
                }
                tokenizer.next();
            } else if ( !parseSingle(single, numbers, strings, nodeList, false) ) {
                return false;
            }
        } else if ( !parseSingle(type, numbers, strings, nodeList, false) ) {
            return false;
        }
        value[0] = new WrlFieldValue(type, numbers, strings, nodeList);
        return !failed;
    }

    private boolean parseSingle(WrlFieldTypeId single, ArrayList<Double> numbers, ArrayList<String> strings, ArrayList<WrlNode> nodeList, boolean inList)
    {
        String typeName = WrlFieldType.getName(single);
        double[] number = {0.0};
        switch ( single ) {
          case WRL_SFBOOL: {
            _WrlToken token = tokenizer.next();
            if ( token.is("TRUE") || token.is("FALSE") ) {
                numbers.add(token.is("TRUE") ? 1.0 : 0.0);
                return true;
            }
            failAt(token, String.valueOf("SFBool value expected (TRUE or FALSE)"));
            return false;
          }
          case WRL_SFSTRING: {
            _WrlToken token = tokenizer.next();
            if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_STRING ) {
                strings.add(token.getText());
                return true;
            }
            failAt(token, String.valueOf("SFString value expected"));
            return false;
          }
          case WRL_SFNODE: {
            if ( tokenizer.peek().is("NULL") ) {
                _WrlToken token = tokenizer.next();
                if ( inList ) {
                    report(WrlDiagnosticSeverity.WRL_WARNING, token.getLine(), String.valueOf("NULL in a list of nodes is ignored"));
                }
                return true;
            }
            WrlNode[] node = {null};
            if ( !parseNodeStatement(node) ) {
                return false;
            }
            if ( node[0] != null ) {
                nodeList.add(node[0]);
            }
            return true;
          }
          case WRL_SFIMAGE: {
            double[] size = new double[3];
            int line = tokenizer.peek().getLine();
            for ( int i = 0; i < 3; i++ ) {
                if ( !parseNumber(true, typeName, number) ) {
                    return false;
                }
                size[i] = number[0];
                numbers.add(size[i]);
            }
            if ( size[0] < 0 || size[1] < 0 || size[2] < 0 || size[2] > 4 ) {
                fail(line, String.valueOf("SFImage needs a width, a height and 0 to 4 components"));
                return false;
            }
            long pixels = (long)(size[0]) * (long)(size[1]);
            for ( int i = 0; i < pixels; i++ ) {
                if ( tokenizer.peek().getKind() != _WrlTokenKind.WRL_TOKEN_NUMBER ) {
                    fail(line, String.valueOf("SFImage of ") +
                        String.valueOf((long)(size[0])) + " x " +
                        String.valueOf((long)(size[1])) + " pixels has " +
                        String.valueOf(i) + " pixel values");
                    return false;
                }
                if ( !parseNumber(true, typeName, number) ) {
                    return false;
                }
                numbers.add(number[0]);
            }
            return true;
          }
          case WRL_SFINT32:
            if ( !parseNumber(true, typeName, number) ) {
                return false;
            }
            numbers.add(number[0]);
            return true;
          default:
            for ( int i = 0; i < WrlFieldType.getComponents(single); i++ ) {
                if ( !parseNumber(false, typeName, number) ) {
                    return false;
                }
                numbers.add(number[0]);
            }
            return true;
        }
    }

    private boolean parseNumber(boolean integer, String typeName, double[] value)
    {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_NUMBER && convertNumber(token.getText(), integer, value) ) {
            return true;
        }
        failAt(token, String.valueOf(typeName) + " value expected");
        return false;
    }

    /**
    Skips the value of an unknown field: a list, a node, or a run of atoms
    */
    private void skipValue()
    {
        _WrlToken token = tokenizer.peek();
        if ( token.is("[") ) {
            tokenizer.next();
            skipBlock("[", "]");
            return;
        }
        if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_WORD ) {
            tokenizer.next();
            if ( token.is("TRUE") || token.is("FALSE") || token.is("NULL") ) {
                return;
            }
            if ( token.is("USE") ) {
                tokenizer.next();
                return;
            }
            if ( token.is("DEF") ) {
                tokenizer.next();
                tokenizer.next();
            }
            if ( tokenizer.peek().is("{") ) {
                tokenizer.next();
                skipBlock("{", "}");
            }
            return;
        }
        while ( tokenizer.peek().getKind() == _WrlTokenKind.WRL_TOKEN_NUMBER || tokenizer.peek().getKind() == _WrlTokenKind.WRL_TOKEN_STRING ) {
            tokenizer.next();
        }
    }

    /**
    Skips up to the close that matches an open already read
    */
    private void skipBlock(String open, String close)
    {
        int depth = 1;
        while ( depth > 0 && !failed ) {
            _WrlToken token = tokenizer.next();
            if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_END ) {
                fail(token.getLine(), String.valueOf("end of file inside a skipped \"") + open + "\" block");
            } else if ( token.getKind() == _WrlTokenKind.WRL_TOKEN_ERROR ) {
                fail(token.getLine(), token.getText());
            } else if ( token.is(open) ) {
                depth++;
            } else if ( token.is(close) ) {
                depth--;
            }
        }
    }

    private void deleteOwned()
    {
        for ( int i = 0; i < routes.size(); i++ ) {
        }
        for ( int i = 0; i < nodes.size(); i++ ) {
        }
        for ( int i = 0; i < prototypes.size(); i++ ) {
        }
        routes.clear();
        nodes.clear();
        prototypes.clear();
    }

    public _WrlParser(PersistenceElement source, ArrayList<WrlDiagnostic> inDiagnostics)
    {
        this.tokenizer = new _WrlTokenizer(source);
        this.diagnostics = inDiagnostics;
        this.failed = false;
        this.nodes = new ArrayList<WrlNode>();
        this.prototypes = new ArrayList<WrlPrototype>();
        this.routes = new ArrayList<WrlRoute>();
        this.scopes = new ArrayList<_WrlScope>();
        
    }


    /**
    A whole file; nullptr when an error stopped the parse
    */
    public WrlDocument parseDocument()
    {
        String header = tokenizer.readFirstLine();
        if ( !header.startsWith(WrlDocument.getDefaultHeader()) ) {
            if ( header.startsWith("#VRML") ) {
                fail(1, String.valueOf("unsupported header ") + quoted(header) +
                    ": only VRML 97 (#VRML V2.0 utf8) is read");
            } else {
                fail(1, String.valueOf("missing #VRML V2.0 utf8 header"));
            }
            return null;
        }
        scopes.add(new _WrlScope(null));
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();
        parseStatements(statements, false);
        if ( tokenizer.hasReadFailed() ) {
            fail(0, String.valueOf("the data could not be read"));
        }
        if ( failed ) {
            deleteOwned();
            return null;
        }
        WrlDocument document = new WrlDocument(header, statements, nodes, prototypes, routes);
        nodes.clear();
        prototypes.clear();
        routes.clear();
        return document;
    }

    /**
    A list of node interfaces, `Name [ declarations ]`, as the built-in
    table writes them. The types are new and belong to the caller.
    */
    public boolean parseInterfaceTable(ArrayList<WrlNodeType> types)
    {
        scopes.add(new _WrlScope(null));
        while ( !failed && tokenizer.peek().getKind() != _WrlTokenKind.WRL_TOKEN_END ) {
            String[] name = {""};
            if ( !expectWord(name, "a node type name") || !expect("[", "after the node type name") ) {
                break;
            }
            ArrayList<WrlFieldDeclaration> declarations = new ArrayList<WrlFieldDeclaration>();
            while ( !failed && !tokenizer.peek().is("]") ) {
                _WrlToken access = tokenizer.next();
                parseDeclaration(access, declarations, true, false, true);
            }
            if ( !failed && expect("]", "at the end of the interface") ) {
                types.add(new WrlNodeType(name[0], declarations, null, name[0].equals("Script")));
            }
        }
        deleteOwned();
        return !failed;
    }

    /**
    Text of a number as VRML writes it (Annex A.4): float, or int32 when `integer`
    */
    public static boolean convertNumber(String text, boolean integer, double[] value)
    {
        String s = text;
        int n = s.length();
        int i = 0;
        boolean negative = false;
        if ( i < n && (s.charAt(i) == '+' || s.charAt(i) == '-') ) {
            negative = s.charAt(i) == '-';
            i++;
        }
        if ( integer ) {
            double accumulated = 0.0;
            int digits = 0;
            if ( i + 1 < n && s.charAt(i) == '0' && (s.charAt(i + 1) == 'x' || s.charAt(i + 1) == 'X') ) {
                for ( i += 2; i < n && hexDigit(s.charAt(i)) >= 0; i++, digits++ ) {
                    accumulated = accumulated * 16.0 + hexDigit(s.charAt(i));
                }
            } else {
                for ( ; i < n && isDigit(s.charAt(i)); i++, digits++ ) {
                    accumulated = accumulated * 10.0 + (s.charAt(i) - '0');
                }
            }
            if ( digits == 0 || i != n ) {
                return false;
            }
            value[0] = negative ? -accumulated : accumulated;
            return true;
        }
        int digits = 0;
        for ( ; i < n && isDigit(s.charAt(i)); i++ ) {
            digits++;
        }
        if ( i < n && s.charAt(i) == '.' ) {
            for ( i++; i < n && isDigit(s.charAt(i)); i++ ) {
                digits++;
            }
        }
        if ( digits == 0 ) {
            return false;
        }
        if ( i < n && (s.charAt(i) == 'e' || s.charAt(i) == 'E') ) {
            i++;
            if ( i < n && (s.charAt(i) == '+' || s.charAt(i) == '-') ) {
                i++;
            }
            int exponentDigits = 0;
            for ( ; i < n && isDigit(s.charAt(i)); i++ ) {
                exponentDigits++;
            }
            if ( exponentDigits == 0 ) {
                return false;
            }
        }
        if ( i != n ) {
            return false;
        }
        // The text is checked above: Double.parseDouble reads all of it, and
        // rounds correctly as strtod does
        value[0] = Double.parseDouble(s);
        return true;
    }

    private static String quoted(String text)
    {
        return String.valueOf("\"") + text + "\"";
    }

    /**
    What a token is, for messages
    */
    private static String describe(_WrlToken token)
    {
        switch ( token.getKind() ) {
          case WRL_TOKEN_END:
            return String.valueOf("the end of the file");
          case WRL_TOKEN_STRING:
            return String.valueOf("the string ") + quoted(token.getText());
          default:
            return quoted(token.getText());
        }
    }

    /**
    VRML 97, 4.8.3: which inner access an interface access may be IS-mapped to
    */
    private static boolean isMappable(WrlFieldAccess inner, WrlFieldAccess outer)
    {
        if ( outer == WrlFieldAccess.WRL_EXPOSED_FIELD ) {
            return inner == WrlFieldAccess.WRL_EXPOSED_FIELD;
        }
        if ( inner == WrlFieldAccess.WRL_EXPOSED_FIELD ) {
            return true;
        }
        return inner == outer;
    }

    private static boolean accessFromName(String name, WrlFieldAccess[] access)
    {
        for ( int i = WrlFieldAccess.WRL_FIELD.ordinal(); i <= WrlFieldAccess.WRL_EVENT_OUT.ordinal(); i++ ) {
            WrlFieldAccess candidate = WrlFieldAccess.values()[i];
            if ( name.equals(WrlFieldDeclaration.getAccessName(candidate)) ) {
                access[0] = candidate;
                return true;
            }
        }
        return false;
    }

    private static boolean isDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    private static int hexDigit(char c)
    {
        if ( c >= '0' && c <= '9' ) {
            return c - '0';
        }
        if ( c >= 'a' && c <= 'f' ) {
            return c - 'a' + 10;
        }
        if ( c >= 'A' && c <= 'F' ) {
            return c - 'A' + 10;
        }
        return -1;
    }


}
