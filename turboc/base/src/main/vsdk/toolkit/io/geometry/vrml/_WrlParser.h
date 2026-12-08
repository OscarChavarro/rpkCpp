#ifndef __WRL_PARSER__
#define __WRL_PARSER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlTokenizer.h"

/**
A name scope of VRML 97 (4.4.3): the file, or one PROTO body. It holds the
DEF names and the PROTO types declared in it, and inside a PROTO body the
interface that IS refers to.
*/
class _WrlScope {
  private:
    HashMap<String, const WrlNode *> names;
    HashMap<String, const WrlNodeType *> types;
    const ArrayList<WrlFieldDeclaration> *interfaceDeclarations;

  public:
    explicit _WrlScope(const ArrayList<WrlFieldDeclaration> *inInterfaceDeclarations);

    void define(const String &name, const WrlNode *node);
    const WrlNode *findName(const String &name) const;
    void declareType(const WrlNodeType *type);
    const WrlNodeType *findType(const String &name) const;
    const ArrayList<WrlFieldDeclaration> *getInterfaceDeclarations() const;
};

/**
Recursive descent parser of the VRML 97 grammar (Annex A), directed by the
declared types of the fields. Problems become diagnostics: unknown nodes and
fields, undefined names and wrong IS or ROUTE types are reported and
skipped; malformed values and structure stop the parse.
*/
class _WrlParser {
  private:
    _WrlTokenizer tokenizer;
    ArrayList<WrlDiagnostic> *diagnostics;
    BOOLEAN failed;
    ArrayList<WrlNode *> nodes;
    ArrayList<WrlPrototype *> prototypes;
    ArrayList<WrlRoute *> routes;
    ArrayList<_WrlScope *> scopes;

    void report(WrlDiagnosticSeverity severity, int line, const String &message);
    void fail(int line, const String &message);
    void failAt(const _WrlToken &token, const String &expected);
    BOOLEAN expect(const char *symbol, const char *context);
    BOOLEAN expectWord(String *word, const char *what);

    const WrlNodeType *findType(const String &name) const;
    _WrlScope *currentScope() const;

    void parseStatements(ArrayList<WrlStatement> *statements, BOOLEAN inProtoBody);
    void parseStatement(ArrayList<WrlStatement> *statements);
    BOOLEAN parseNodeStatement(const WrlNode **node);
    BOOLEAN parseNode(const String &defName, const _WrlToken &typeToken, const WrlNode **node);
    void parseNodeBodyElement(
        const WrlNodeType *type,
        ArrayList<WrlNodeField> *fields,
        ArrayList<WrlFieldDeclaration> *interfaceDeclarations,
        ArrayList<WrlStatement> *statements);
    BOOLEAN parseDeclaration(
        const _WrlToken &accessToken,
        ArrayList<WrlFieldDeclaration> *declarations,
        BOOLEAN withValues,
        BOOLEAN mayMap,
        BOOLEAN exposedAllowed);
    BOOLEAN checkIsTarget(
        const WrlFieldDeclaration &inner,
        const String &innerName,
        int line,
        const String &target);
    void parseProto(int line, ArrayList<WrlStatement> *statements);
    void parseExternProto(int line, ArrayList<WrlStatement> *statements);
    void parseRoute(int line, ArrayList<WrlStatement> *statements);

    BOOLEAN parseValue(WrlFieldTypeId type, WrlFieldValue *value);
    BOOLEAN parseSingle(
        WrlFieldTypeId single,
        ArrayList<double> *numbers,
        ArrayList<String> *strings,
        ArrayList<const WrlNode *> *nodeList,
        BOOLEAN inList);
    BOOLEAN parseNumber(BOOLEAN integer, const char *typeName, double *value);
    void skipValue();
    void skipBlock(const char *open, const char *close);

    void deleteOwned();

  public:
    explicit _WrlParser(PersistenceElement *source, ArrayList<WrlDiagnostic> *inDiagnostics);
    ~_WrlParser();
  private:
    _WrlParser(const _WrlParser &);
    _WrlParser &operator=(const _WrlParser &);
  public:

    /// A whole file; nullptr when an error stopped the parse
    WrlDocument *parseDocument();

    /**
    A list of node interfaces, `Name [ declarations ]`, as the built-in
    table writes them. The types are new and belong to the caller.
    */
    BOOLEAN parseInterfaceTable(ArrayList<WrlNodeType *> *types);

    /// Text of a number as VRML writes it (Annex A.4): float, or int32 when `integer`
    static BOOLEAN convertNumber(const String &text, BOOLEAN integer, double *value);
};

#endif
