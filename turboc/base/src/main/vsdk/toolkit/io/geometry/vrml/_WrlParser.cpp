#include "vsdk/toolkit/common/VSDK.h"
#include <stdlib.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

//= _WrlScope ================================================================

_WrlScope::_WrlScope(const ArrayList<WrlFieldDeclaration> *inInterfaceDeclarationsRef):
    names(),
    types(),
    interfaceDeclarationsRef(inInterfaceDeclarationsRef)
{
}

void
_WrlScope::define(const String &name, const WrlNode *nodeRef)
{
    names.put(name, nodeRef);
}

const WrlNode *
_WrlScope::findName(const String &name) const
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *nodeRef = names.get(name);
    return nodeRef == NULL ? NULL : *nodeRef;
}

void
_WrlScope::declareType(const WrlNodeType *typeRef)
{
    types.put(typeRef->getName(), typeRef);
}

const WrlNodeType *
_WrlScope::findType(const String &name) const
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNodeType *const *typeRef = types.get(name);
    return typeRef == NULL ? NULL : *typeRef;
}

const ArrayList<WrlFieldDeclaration> *
_WrlScope::getInterfaceDeclarations() const
{
    return interfaceDeclarationsRef;
}

//= Helpers ===================================================================

static String
quoted(const String &text)
{
    return String("\"") + text + "\"";
}

/// What a token is, for messages
static String
describe(const _WrlToken &token)
{
    switch ( token.getKind() ) {
      case WRL_TOKEN_END:
        return String("the end of the file");
      case WRL_TOKEN_STRING:
        return String("the string ") + quoted(token.getText());
      default:
        return quoted(token.getText());
    }
}

/// VRML 97, 4.8.3: which inner access an interface access may be IS-mapped to
static BOOLEAN
isMappable(WrlFieldAccess inner, WrlFieldAccess outer)
{
    if ( outer == WRL_EXPOSED_FIELD ) {
        return inner == WRL_EXPOSED_FIELD;
    }
    if ( inner == WRL_EXPOSED_FIELD ) {
        return TRUE;
    }
    return inner == outer;
}

/// BORROW: `accessRef`: valid during the call; never deleted here.
static BOOLEAN
accessFromName(const String &name, WrlFieldAccess *accessRef)
{
    for ( int i = WRL_FIELD; i <= WRL_EVENT_OUT; i++ ) {
        WrlFieldAccess candidate = ((WrlFieldAccess)(i));
        if ( name.equals(WrlFieldDeclaration::getAccessName(candidate)) ) {
            *accessRef = candidate;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOLEAN
isDigit(char c)
{
    return c >= '0' && c <= '9';
}

static int
hexDigit(char c)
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


//= _WrlParser ================================================================

_WrlParser::_WrlParser(PersistenceElement *sourceRef, ArrayList<WrlDiagnostic> *inDiagnosticsRef):
    tokenizer(sourceRef),
    diagnosticsRef(inDiagnosticsRef),
    failed(FALSE),
    nodes(),
    prototypes(),
    routes(),
    scopes()
{
}

_WrlParser::~_WrlParser()
{
    deleteOwned();
    for ( long i = 0; i < scopes.size(); i++ ) {
        delete scopes.get(i);
    }
}

void
_WrlParser::deleteOwned()
{
    long i;
    for ( i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( i = 0; i < prototypes.size(); i++ ) {
        delete prototypes.get(i);
    }
    routes.clear();
    nodes.clear();
    prototypes.clear();
}

void
_WrlParser::report(WrlDiagnosticSeverity severity, int line, const String &message)
{
    if ( diagnosticsRef != NULL ) {
        diagnosticsRef->add(WrlDiagnostic(severity, line, message));
    }
}

void
_WrlParser::fail(int line, const String &message)
{
    if ( !failed ) {
        report(WRL_ERROR, line, message);
    }
    failed = TRUE;
}

void
_WrlParser::failAt(const _WrlToken &token, const String &expected)
{
    if ( token.getKind() == WRL_TOKEN_ERROR ) {
        fail(token.getLine(), token.getText());
    } else {
        fail(token.getLine(), expected + ", found " + describe(token));
    }
}

BOOLEAN
_WrlParser::expect(const char *symbolRef, const char *contextRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.is(symbolRef) ) {
        return TRUE;
    }
    failAt(token, String("\"") + symbolRef + "\" expected " + contextRef);
    return FALSE;
}

BOOLEAN
_WrlParser::expectWord(String *wordRef, const char *whatRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.getKind() == WRL_TOKEN_WORD ) {
        *wordRef = token.getText();
        return TRUE;
    }
    failAt(token, String(whatRef) + " expected");
    return FALSE;
}

_WrlScope *
_WrlParser::currentScope() const
{
    return scopes.get(scopes.size() - 1);
}

const WrlNodeType *
_WrlParser::findType(const String &name) const
{
    for ( long i = scopes.size() - 1; i >= 0; i-- ) {
        /// BORROW: result of `_WrlScope::findType`; valid in this function; never deleted here.
        const WrlNodeType *typeRef = scopes.get(i)->findType(name);
        if ( typeRef != NULL ) {
            return typeRef;
        }
    }
    return WrlBuiltInNodeTypes::find(name);
}

//= Statements ================================================================

WrlDocument *
_WrlParser::parseDocument()
{
    String header = tokenizer.readFirstLine();
    if ( !header.startsWith(WrlDocument::getDefaultHeader()) ) {
        if ( header.startsWith("#VRML") ) {
            fail(1, String("unsupported header ") + quoted(header) +
                ": only VRML 97 (#VRML V2.0 utf8) is read");
        } else {
            fail(1, String("missing #VRML V2.0 utf8 header"));
        }
        return NULL;
    }
    scopes.add(new _WrlScope(NULL));
    ArrayList<WrlStatement> statements;
    parseStatements(&statements, FALSE);
    if ( tokenizer.hasReadFailed() ) {
        fail(0, String("the data could not be read"));
    }
    if ( failed ) {
        deleteOwned();
        return NULL;
    }
    /// OWN: returned to the caller.
    WrlDocument *document = new WrlDocument(header, statements, nodes, prototypes, routes);
    nodes.clear();
    prototypes.clear();
    routes.clear();
    return document;
}

BOOLEAN
_WrlParser::parseInterfaceTable(ArrayList<WrlNodeType *> *typesRef)
{
    scopes.add(new _WrlScope(NULL));
    while ( !failed && tokenizer.peek().getKind() != WRL_TOKEN_END ) {
        String name;
        if ( !expectWord(&name, "a node type name") || !expect("[", "after the node type name") ) {
            break;
        }
        ArrayList<WrlFieldDeclaration> declarations;
        while ( !failed && !tokenizer.peek().is("]") ) {
            _WrlToken access = tokenizer.next();
            parseDeclaration(access, &declarations, TRUE, FALSE, TRUE);
        }
        if ( !failed && expect("]", "at the end of the interface") ) {
            typesRef->add(new WrlNodeType(name, declarations, NULL, name.equals("Script")));
        }
    }
    deleteOwned();
    return !failed;
}

void
_WrlParser::parseStatements(ArrayList<WrlStatement> *statementsRef, BOOLEAN inProtoBody)
{
    while ( !failed ) {
        _WrlToken token = tokenizer.peek();
        if ( token.getKind() == WRL_TOKEN_END ) {
            if ( inProtoBody ) {
                fail(token.getLine(), String("end of file inside a PROTO body"));
            }
            return;
        }
        if ( token.is("}") ) {
            if ( !inProtoBody ) {
                fail(token.getLine(), String("unexpected \"}\""));
            }
            return;
        }
        parseStatement(statementsRef);
    }
}

void
_WrlParser::parseStatement(ArrayList<WrlStatement> *statementsRef)
{
    _WrlToken token = tokenizer.peek();
    if ( token.is("PROTO") ) {
        tokenizer.next();
        parseProto(token.getLine(), statementsRef);
    } else if ( token.is("EXTERNPROTO") ) {
        tokenizer.next();
        parseExternProto(token.getLine(), statementsRef);
    } else if ( token.is("ROUTE") ) {
        tokenizer.next();
        parseRoute(token.getLine(), statementsRef);
    } else {
        /// ARENA: node of the `nodes` list of this parser; deleted with the document; null if
        /// skipped.
        const WrlNode *nodeRef = NULL;
        if ( parseNodeStatement(&nodeRef) && nodeRef != NULL ) {
            statementsRef->add(WrlStatement::ofNode(nodeRef));
        }
    }
}

/**
`nodeRef`, `DEF name node` or `USE name`. *node is nullptr (and true is
returned) for a node that was reported and skipped
*/
BOOLEAN
_WrlParser::parseNodeStatement(const WrlNode **nodeRef)
{
    *nodeRef = NULL;
    _WrlToken token = tokenizer.next();
    if ( token.is("DEF") ) {
        String name;
        if ( !expectWord(&name, "a name after DEF") ) {
            return FALSE;
        }
        _WrlToken typeToken = tokenizer.next();
        if ( !parseNode(name, typeToken, nodeRef) ) {
            return FALSE;
        }
        if ( *nodeRef != NULL ) {
            currentScope()->define(name, *nodeRef);
        }
        return TRUE;
    }
    if ( token.is("USE") ) {
        String name;
        if ( !expectWord(&name, "a name after USE") ) {
            return FALSE;
        }
        *nodeRef = currentScope()->findName(name);
        if ( *nodeRef == NULL ) {
            report(WRL_ERROR, token.getLine(), String("USE of the undefined name ") + name);
        }
        return TRUE;
    }
    return parseNode(String(), token, nodeRef);
}

BOOLEAN
_WrlParser::parseNode(const String &defName, const _WrlToken &typeToken, const WrlNode **nodeRef)
{
    *nodeRef = NULL;
    if ( typeToken.getKind() != WRL_TOKEN_WORD || typeToken.is("NULL") || typeToken.is("IS") ) {
        failAt(typeToken, String("a node expected"));
        return FALSE;
    }
    /// BORROW: result of `_WrlParser::findType`; valid in this function; never deleted here.
    const WrlNodeType *typeRef = findType(typeToken.getText());
    if ( !expect("{", "after the node type") ) {
        return FALSE;
    }
    if ( typeRef == NULL ) {
        report(WRL_ERROR, typeToken.getLine(), String("unknown node type ") + typeToken.getText());
        skipBlock("{", "}");
        return !failed;
    }

    ArrayList<WrlNodeField> fields;
    ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    ArrayList<WrlStatement> statements;
    while ( !failed ) {
        _WrlToken token = tokenizer.peek();
        if ( token.is("}") ) {
            tokenizer.next();
            break;
        }
        if ( token.getKind() == WRL_TOKEN_END ) {
            fail(token.getLine(), String("end of file inside the node ") + typeRef->getName());
            break;
        }
        parseNodeBodyElement(typeRef, &fields, &interfaceDeclarations, &statements);
    }
    if ( failed ) {
        return FALSE;
    }
    /// OWN: ownership passes to the `nodes` list, and then to the document.
    WrlNode *created = new WrlNode(typeRef, defName, fields, interfaceDeclarations, statements,
        typeToken.getLine());
    nodes.add(created);
    *nodeRef = created;
    return TRUE;
}

void
_WrlParser::parseNodeBodyElement(
    const WrlNodeType *typeRef,
    ArrayList<WrlNodeField> *fieldsRef,
    ArrayList<WrlFieldDeclaration> *interfaceDeclarationsRef,
    ArrayList<WrlStatement> *statementsRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.getKind() != WRL_TOKEN_WORD ) {
        failAt(token, String("a field of ") + typeRef->getName() + " expected");
        return;
    }
    if ( token.is("PROTO") ) {
        parseProto(token.getLine(), statementsRef);
        return;
    }
    if ( token.is("EXTERNPROTO") ) {
        parseExternProto(token.getLine(), statementsRef);
        return;
    }
    if ( token.is("ROUTE") ) {
        parseRoute(token.getLine(), statementsRef);
        return;
    }
    WrlFieldAccess access;
    if ( typeRef->isScript() && accessFromName(token.getText(), &access) ) {
        parseDeclaration(token, interfaceDeclarationsRef, TRUE, TRUE, FALSE);
        return;
    }

    const String &name = token.getText();
    /// BORROW: result of `WrlNodeType::findDeclaration`, result of `WrlNodeType::findEventIn`,
    /// result of `WrlNodeType::findEventOut`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findDeclaration(name);
    if ( declarationRef == NULL ) {
        declarationRef = WrlNodeType::findIn(*interfaceDeclarationsRef, name);
    }
    if ( tokenizer.peek().is("IS") ) {
        tokenizer.next();
        String target;
        if ( !expectWord(&target, "an interface name after IS") ) {
            return;
        }
        if ( declarationRef == NULL ) {
            declarationRef = typeRef->findEventIn(name);
        }
        if ( declarationRef == NULL ) {
            declarationRef = typeRef->findEventOut(name);
        }
        if ( declarationRef == NULL ) {
            report(WRL_ERROR, token.getLine(), typeRef->getName() + " has no field or event " + name);
        } else if ( checkIsTarget(*declarationRef, name, token.getLine(), target) ) {
            fieldsRef->add(WrlNodeField(name, target));
        }
        return;
    }
    if ( declarationRef == NULL ) {
        report(WRL_ERROR, token.getLine(), typeRef->getName() + " has no field " + name);
        skipValue();
        return;
    }
    if ( !declarationRef->holdsValue() ) {
        fail(token.getLine(), String(WrlFieldDeclaration::getAccessName(declarationRef->getAccess())) +
            " " + name + " of " + typeRef->getName() + " can not have a value");
        return;
    }
    WrlFieldValue value;
    if ( !parseValue(declarationRef->getType(), &value) ) {
        return;
    }
    for ( long i = 0; i < fieldsRef->size(); i++ ) {
        if ( fieldsRef->get(i).getName().equals(name) ) {
            report(WRL_WARNING, token.getLine(), String("field ") + name +
                " is written twice; the last value is used");
            break;
        }
    }
    fieldsRef->add(WrlNodeField(name, value));
}

/**
One interface declaration, its access keyword already read: `field type
name value`, `eventIn type name`, and in a Script inside a PROTO body
`... IS name`
*/
BOOLEAN
_WrlParser::parseDeclaration(
    const _WrlToken &accessToken,
    ArrayList<WrlFieldDeclaration> *declarationsRef,
    BOOLEAN withValues,
    BOOLEAN mayMap,
    BOOLEAN exposedAllowed)
{
    WrlFieldAccess access;
    if ( accessToken.getKind() != WRL_TOKEN_WORD || !accessFromName(accessToken.getText(), &access) ) {
        failAt(accessToken, String("field, exposedField, eventIn or eventOut expected"));
        return FALSE;
    }
    if ( access == WRL_EXPOSED_FIELD && !exposedAllowed ) {
        report(WRL_ERROR, accessToken.getLine(), String("a Script can not declare an exposedField"));
    }
    String typeName;
    String name;
    if ( !expectWord(&typeName, "a field type") ) {
        return FALSE;
    }
    WrlFieldTypeId type = WrlFieldType::fromName(typeName);
    if ( type == WRL_UNKNOWN_FIELD_TYPE ) {
        fail(accessToken.getLine(), String("unknown field type ") + typeName);
        return FALSE;
    }
    if ( !expectWord(&name, "a field name") ) {
        return FALSE;
    }
    if ( WrlNodeType::findIn(*declarationsRef, name) != NULL ) {
        report(WRL_ERROR, accessToken.getLine(), String("the interface declares ") + name + " twice");
    }
    if ( mayMap && tokenizer.peek().is("IS") ) {
        tokenizer.next();
        String target;
        if ( !expectWord(&target, "an interface name after IS") ) {
            return FALSE;
        }
        WrlFieldDeclaration inner(access, type, name, FALSE, WrlFieldValue(), String());
        if ( checkIsTarget(inner, name, accessToken.getLine(), target) ) {
            declarationsRef->add(WrlFieldDeclaration(access, type, name, FALSE, WrlFieldValue(), target));
        }
        return !failed;
    }
    WrlFieldValue value;
    BOOLEAN hasValue = FALSE;
    if ( withValues && (access == WRL_FIELD || access == WRL_EXPOSED_FIELD) ) {
        if ( !parseValue(type, &value) ) {
            return FALSE;
        }
        hasValue = TRUE;
    }
    declarationsRef->add(WrlFieldDeclaration(access, type, name, hasValue, value, String()));
    return TRUE;
}

/// VRML 97, 4.8.3: the interface declares the target, with the same type and a compatible access
BOOLEAN
_WrlParser::checkIsTarget(
    const WrlFieldDeclaration &inner,
    const String &innerName,
    int line,
    const String &target)
{
    /// BORROW: result of `_WrlScope::getInterfaceDeclarations`; valid in this function; never
    /// deleted here.
    const ArrayList<WrlFieldDeclaration> *interfaceDeclarationsRef =
        currentScope()->getInterfaceDeclarations();
    if ( interfaceDeclarationsRef == NULL ) {
        report(WRL_ERROR, line, String("IS outside a PROTO body"));
        return FALSE;
    }
    /// BORROW: result of `WrlNodeType::findIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *outerRef = WrlNodeType::findIn(*interfaceDeclarationsRef, target);
    if ( outerRef == NULL ) {
        report(WRL_ERROR, line, String("IS refers to ") + target +
            ", which the PROTO interface does not declare");
        return FALSE;
    }
    if ( outerRef->getType() != inner.getType() ) {
        report(WRL_ERROR, line, String("IS maps ") + WrlFieldType::getName(inner.getType()) + " " +
            innerName + " to the " + WrlFieldType::getName(outerRef->getType()) + " " +
            WrlFieldDeclaration::getAccessName(outerRef->getAccess()) + " " + target);
        return FALSE;
    }
    if ( !isMappable(inner.getAccess(), outerRef->getAccess()) ) {
        report(WRL_ERROR, line, String("IS can not map the ") +
            WrlFieldDeclaration::getAccessName(inner.getAccess()) + " " + innerName + " to the " +
            WrlFieldDeclaration::getAccessName(outerRef->getAccess()) + " " + target);
        return FALSE;
    }
    return TRUE;
}

void
_WrlParser::parseProto(int line, ArrayList<WrlStatement> *statementsRef)
{
    String name;
    if ( !expectWord(&name, "a PROTO name") || !expect("[", "after the PROTO name") ) {
        return;
    }
    ArrayList<WrlFieldDeclaration> declarations;
    while ( !failed && !tokenizer.peek().is("]") ) {
        _WrlToken access = tokenizer.next();
        parseDeclaration(access, &declarations, TRUE, FALSE, TRUE);
    }
    if ( failed || !expect("]", "at the end of the PROTO interface") ||
         !expect("{", "at the start of the PROTO body") ) {
        return;
    }
    /// OWN: handed to list `scopes`, deleted in this function.
    _WrlScope *scope = new _WrlScope(&declarations);
    scopes.add(scope);
    ArrayList<WrlStatement> body;
    parseStatements(&body, TRUE);
    scopes.remove(scopes.size() - 1);
    delete scope;
    if ( failed || !expect("}", "at the end of the PROTO body") ) {
        return;
    }
    BOOLEAN hasNode = FALSE;
    for ( long i = 0; i < body.size(); i++ ) {
        if ( body.get(i).getKind() == WRL_NODE_STATEMENT ) {
            hasNode = TRUE;
        }
    }
    if ( !hasNode ) {
        report(WRL_ERROR, line, String("the PROTO ") + name + " has no node in its body");
    }
    /// OWN: handed to list `prototypes`, handed to `prototypeRef`.
    WrlPrototype *prototype = new WrlPrototype(name, declarations, body, line);
    prototypes.add(prototype);
    currentScope()->declareType(prototype->getNodeType());
    statementsRef->add(WrlStatement::ofPrototype(prototype));
}

void
_WrlParser::parseExternProto(int line, ArrayList<WrlStatement> *statementsRef)
{
    String name;
    if ( !expectWord(&name, "an EXTERNPROTO name") || !expect("[", "after the EXTERNPROTO name") ) {
        return;
    }
    ArrayList<WrlFieldDeclaration> declarations;
    while ( !failed && !tokenizer.peek().is("]") ) {
        _WrlToken access = tokenizer.next();
        parseDeclaration(access, &declarations, FALSE, FALSE, TRUE);
    }
    if ( failed || !expect("]", "at the end of the EXTERNPROTO interface") ) {
        return;
    }
    WrlFieldValue urls;
    if ( !parseValue(WRL_MFSTRING, &urls) ) {
        return;
    }
    ArrayList<String> urlList;
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        urlList.add(urls.getString(i));
    }
    /// OWN: handed to list `prototypes`, handed to `prototypeRef`.
    WrlPrototype *prototype = new WrlPrototype(name, declarations, urlList, line);
    prototypes.add(prototype);
    currentScope()->declareType(prototype->getNodeType());
    statementsRef->add(WrlStatement::ofPrototype(prototype));
}

void
_WrlParser::parseRoute(int line, ArrayList<WrlStatement> *statementsRef)
{
    String fromName;
    String fromEvent;
    String toName;
    String toEvent;
    if ( !expectWord(&fromName, "a node name after ROUTE") || !expect(".", "after the node name") ||
         !expectWord(&fromEvent, "an eventOut name") || !expect("TO", "in the ROUTE") ||
         !expectWord(&toName, "a node name after TO") || !expect(".", "after the node name") ||
         !expectWord(&toEvent, "an eventIn name") ) {
        return;
    }
    /// BORROW: result of `_WrlScope::findName`; valid in this function; never deleted here.
    const WrlNode *fromRef = currentScope()->findName(fromName);
    /// BORROW: result of `_WrlScope::findName`; valid in this function; never deleted here.
    const WrlNode *toRef = currentScope()->findName(toName);
    if ( fromRef == NULL ) {
        report(WRL_ERROR, line, String("ROUTE from the undefined node ") + fromName);
    }
    if ( toRef == NULL ) {
        report(WRL_ERROR, line, String("ROUTE to the undefined node ") + toName);
    }
    if ( fromRef == NULL || toRef == NULL ) {
        return;
    }
    /// BORROW: result of `WrlNode::findEventOut`; valid in this function; never deleted here.
    const WrlFieldDeclaration *outRef = fromRef->findEventOut(fromEvent);
    /// BORROW: result of `WrlNode::findEventIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *inRef = toRef->findEventIn(toEvent);
    if ( outRef == NULL ) {
        report(WRL_ERROR, line, String("ROUTE from ") + fromName + "." + fromEvent +
            ", which is not an eventOut of " + fromRef->getTypeName());
    }
    if ( inRef == NULL ) {
        report(WRL_ERROR, line, String("ROUTE to ") + toName + "." + toEvent +
            ", which is not an eventIn of " + toRef->getTypeName());
    }
    if ( outRef == NULL || inRef == NULL ) {
        return;
    }
    if ( outRef->getType() != inRef->getType() ) {
        report(WRL_ERROR, line, String("ROUTE from ") + WrlFieldType::getName(outRef->getType()) +
            " to " + WrlFieldType::getName(inRef->getType()));
        return;
    }
    /// OWN: handed to list `routes`, handed to `routeRef`.
    WrlRoute *route = new WrlRoute(fromRef, fromEvent, toRef, toEvent, line);
    routes.add(route);
    statementsRef->add(WrlStatement::ofRoute(route));
}

//= Values ====================================================================

BOOLEAN
_WrlParser::parseValue(WrlFieldTypeId type, WrlFieldValue *valueRef)
{
    ArrayList<double> numbers;
    ArrayList<String> strings;
    ArrayList<const WrlNode *> nodeList;
    if ( WrlFieldType::isMultiple(type) ) {
        WrlFieldTypeId single = WrlFieldType::getSingleType(type);
        if ( tokenizer.peek().is("[") ) {
            tokenizer.next();
            while ( !failed && !tokenizer.peek().is("]") ) {
                if ( tokenizer.peek().getKind() == WRL_TOKEN_END ) {
                    fail(tokenizer.peek().getLine(), String("end of file inside a list of values"));
                    return FALSE;
                }
                if ( !parseSingle(single, &numbers, &strings, &nodeList, TRUE) ) {
                    return FALSE;
                }
            }
            if ( failed ) {
                return FALSE;
            }
            tokenizer.next();
        } else if ( !parseSingle(single, &numbers, &strings, &nodeList, FALSE) ) {
            return FALSE;
        }
    } else if ( !parseSingle(type, &numbers, &strings, &nodeList, FALSE) ) {
        return FALSE;
    }
    *valueRef = WrlFieldValue(type, numbers, strings, nodeList);
    return !failed;
}

BOOLEAN
_WrlParser::parseSingle(
    WrlFieldTypeId single,
    ArrayList<double> *numbersRef,
    ArrayList<String> *stringsRef,
    ArrayList<const WrlNode *> *nodeListRef,
    BOOLEAN inList)
{
    /// BORROW: result of `WrlFieldType::getName`; valid in this function; never deleted here.
    const char *typeNameRef = WrlFieldType::getName(single);
    double number = 0.0;
    switch ( single ) {
      case WRL_SFBOOL: {
        _WrlToken token = tokenizer.next();
        if ( token.is("TRUE") || token.is("FALSE") ) {
            numbersRef->add(token.is("TRUE") ? 1.0 : 0.0);
            return TRUE;
        }
        failAt(token, String("SFBool value expected (TRUE or FALSE)"));
        return FALSE;
      }
      case WRL_SFSTRING: {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() == WRL_TOKEN_STRING ) {
            stringsRef->add(token.getText());
            return TRUE;
        }
        failAt(token, String("SFString value expected"));
        return FALSE;
      }
      case WRL_SFNODE: {
        if ( tokenizer.peek().is("NULL") ) {
            _WrlToken token = tokenizer.next();
            if ( inList ) {
                report(WRL_WARNING, token.getLine(), String("NULL in a list of nodes is ignored"));
            }
            return TRUE;
        }
        /// ARENA: node of the `nodes` list of this parser; deleted with the document; null if
        /// skipped.
        const WrlNode *nodeRef = NULL;
        if ( !parseNodeStatement(&nodeRef) ) {
            return FALSE;
        }
        if ( nodeRef != NULL ) {
            nodeListRef->add(nodeRef);
        }
        return TRUE;
      }
      case WRL_SFIMAGE: {
        double size[3];
        int line = tokenizer.peek().getLine();
        long i;
        for ( i = 0; i < 3; i++ ) {
            if ( !parseNumber(TRUE, typeNameRef, &size[i]) ) {
                return FALSE;
            }
            numbersRef->add(size[i]);
        }
        if ( size[0] < 0 || size[1] < 0 || size[2] < 0 || size[2] > 4 ) {
            fail(line, String("SFImage needs a width, a height and 0 to 4 components"));
            return FALSE;
        }
        long pixels = ((long)(size[0])) * ((long)(size[1]));
        for ( i = 0; i < pixels; i++ ) {
            if ( tokenizer.peek().getKind() != WRL_TOKEN_NUMBER ) {
                fail(line, String("SFImage of ") +
                    String::valueOf(((long)(size[0]))) + " x " +
                    String::valueOf(((long)(size[1]))) + " pixels has " +
                    String::valueOf(i) + " pixel values");
                return FALSE;
            }
            if ( !parseNumber(TRUE, typeNameRef, &number) ) {
                return FALSE;
            }
            numbersRef->add(number);
        }
        return TRUE;
      }
      case WRL_SFINT32:
        if ( !parseNumber(TRUE, typeNameRef, &number) ) {
            return FALSE;
        }
        numbersRef->add(number);
        return TRUE;
      default:
        for ( int i = 0; i < WrlFieldType::getComponents(single); i++ ) {
            if ( !parseNumber(FALSE, typeNameRef, &number) ) {
                return FALSE;
            }
            numbersRef->add(number);
        }
        return TRUE;
    }
}

BOOLEAN
_WrlParser::parseNumber(BOOLEAN integer, const char *typeNameRef, double *valueRef)
{
    _WrlToken token = tokenizer.next();
    if ( token.getKind() == WRL_TOKEN_NUMBER && convertNumber(token.getText(), integer, valueRef) ) {
        return TRUE;
    }
    failAt(token, String(typeNameRef) + " value expected");
    return FALSE;
}

BOOLEAN
_WrlParser::convertNumber(const String &text, BOOLEAN integer, double *valueRef)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sRef = text.c_str();
    int n = text.length();
    int i = 0;
    BOOLEAN negative = FALSE;
    if ( i < n && (sRef[i] == '+' || sRef[i] == '-') ) {
        negative = sRef[i] == '-';
        i++;
    }
    if ( integer ) {
        double accumulated = 0.0;
        int digits = 0;
        if ( i + 1 < n && sRef[i] == '0' && (sRef[i + 1] == 'x' || sRef[i + 1] == 'X') ) {
            for ( i += 2; i < n && hexDigit(sRef[i]) >= 0; i++, digits++ ) {
                accumulated = accumulated * 16.0 + hexDigit(sRef[i]);
            }
        } else {
            for ( ; i < n && isDigit(sRef[i]); i++, digits++ ) {
                accumulated = accumulated * 10.0 + (sRef[i] - '0');
            }
        }
        if ( digits == 0 || i != n ) {
            return FALSE;
        }
        *valueRef = negative ? -accumulated : accumulated;
        return TRUE;
    }
    int digits = 0;
    for ( ; i < n && isDigit(sRef[i]); i++ ) {
        digits++;
    }
    if ( i < n && sRef[i] == '.' ) {
        for ( i++; i < n && isDigit(sRef[i]); i++ ) {
            digits++;
        }
    }
    if ( digits == 0 ) {
        return FALSE;
    }
    if ( i < n && (sRef[i] == 'e' || sRef[i] == 'E') ) {
        i++;
        if ( i < n && (sRef[i] == '+' || sRef[i] == '-') ) {
            i++;
        }
        int exponentDigits = 0;
        for ( ; i < n && isDigit(sRef[i]); i++ ) {
            exponentDigits++;
        }
        if ( exponentDigits == 0 ) {
            return FALSE;
        }
    }
    if ( i != n ) {
        return FALSE;
    }
    /// BORROW: position inside the parsed text; valid during this call.
    char *endRef = NULL;
    *valueRef = strtod(sRef, &endRef);
    return endRef == sRef + n;
}

/// Skips the value of an unknown field: a list, a node, or a run of atoms
void
_WrlParser::skipValue()
{
    _WrlToken token = tokenizer.peek();
    if ( token.is("[") ) {
        tokenizer.next();
        skipBlock("[", "]");
        return;
    }
    if ( token.getKind() == WRL_TOKEN_WORD ) {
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
    while ( tokenizer.peek().getKind() == WRL_TOKEN_NUMBER || tokenizer.peek().getKind() == WRL_TOKEN_STRING ) {
        tokenizer.next();
    }
}

/// Skips up to the close that matches an open already read
void
_WrlParser::skipBlock(const char *openRef, const char *closeRef)
{
    int depth = 1;
    while ( depth > 0 && !failed ) {
        _WrlToken token = tokenizer.next();
        if ( token.getKind() == WRL_TOKEN_END ) {
            fail(token.getLine(), String("end of file inside a skipped \"") + openRef + "\" block");
        } else if ( token.getKind() == WRL_TOKEN_ERROR ) {
            fail(token.getLine(), token.getText());
        } else if ( token.is(openRef) ) {
            depth++;
        } else if ( token.is(closeRef) ) {
            depth--;
        }
    }
}
