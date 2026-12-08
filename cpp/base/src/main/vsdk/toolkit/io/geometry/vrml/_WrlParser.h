#ifndef __WRL_PARSER__
#define __WRL_PARSER__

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
    java::HashMap<java::String, const WrlNode *> names;
    java::HashMap<java::String, const WrlNodeType *> types;
    const java::ArrayList<WrlFieldDeclaration> *interfaceDeclarations;

  public:
    explicit _WrlScope(const java::ArrayList<WrlFieldDeclaration> *inInterfaceDeclarations);

    void define(const java::String &name, const WrlNode *node);
    const WrlNode *findName(const java::String &name) const;
    void declareType(const WrlNodeType *type);
    const WrlNodeType *findType(const java::String &name) const;
    const java::ArrayList<WrlFieldDeclaration> *getInterfaceDeclarations() const;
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
    java::ArrayList<WrlDiagnostic> *diagnostics;
    bool failed;
    java::ArrayList<WrlNode *> nodes;
    java::ArrayList<WrlPrototype *> prototypes;
    java::ArrayList<WrlRoute *> routes;
    java::ArrayList<_WrlScope *> scopes;

    void report(WrlDiagnosticSeverity severity, int line, const java::String &message);
    void fail(int line, const java::String &message);
    void failAt(const _WrlToken &token, const java::String &expected);
    bool expect(const char *symbol, const char *context);
    bool expectWord(java::String *word, const char *what);

    const WrlNodeType *findType(const java::String &name) const;
    _WrlScope *currentScope() const;

    void parseStatements(java::ArrayList<WrlStatement> *statements, bool inProtoBody);
    void parseStatement(java::ArrayList<WrlStatement> *statements);
    bool parseNodeStatement(const WrlNode **node);
    bool parseNode(const java::String &defName, const _WrlToken &typeToken, const WrlNode **node);
    void parseNodeBodyElement(
        const WrlNodeType *type,
        java::ArrayList<WrlNodeField> *fields,
        java::ArrayList<WrlFieldDeclaration> *interfaceDeclarations,
        java::ArrayList<WrlStatement> *statements);
    bool parseDeclaration(
        const _WrlToken &accessToken,
        java::ArrayList<WrlFieldDeclaration> *declarations,
        bool withValues,
        bool mayMap,
        bool exposedAllowed);
    bool checkIsTarget(
        const WrlFieldDeclaration &inner,
        const java::String &innerName,
        int line,
        const java::String &target);
    void parseProto(int line, java::ArrayList<WrlStatement> *statements);
    void parseExternProto(int line, java::ArrayList<WrlStatement> *statements);
    void parseRoute(int line, java::ArrayList<WrlStatement> *statements);

    bool parseValue(WrlFieldTypeId type, WrlFieldValue *value);
    bool parseSingle(
        WrlFieldTypeId single,
        java::ArrayList<double> *numbers,
        java::ArrayList<java::String> *strings,
        java::ArrayList<const WrlNode *> *nodeList,
        bool inList);
    bool parseNumber(bool integer, const char *typeName, double *value);
    void skipValue();
    void skipBlock(const char *open, const char *close);

    void deleteOwned();

  public:
    explicit _WrlParser(PersistenceElement *source, java::ArrayList<WrlDiagnostic> *inDiagnostics);
    ~_WrlParser();
    _WrlParser(const _WrlParser &) = delete;
    _WrlParser &operator=(const _WrlParser &) = delete;

    /// A whole file; nullptr when an error stopped the parse
    WrlDocument *parseDocument();

    /**
    A list of node interfaces, `Name [ declarations ]`, as the built-in
    table writes them. The types are new and belong to the caller.
    */
    bool parseInterfaceTable(java::ArrayList<WrlNodeType *> *types);

    /// Text of a number as VRML writes it (Annex A.4): float, or int32 when `integer`
    static bool convertNumber(const java::String &text, bool integer, double *value);
};

#endif
