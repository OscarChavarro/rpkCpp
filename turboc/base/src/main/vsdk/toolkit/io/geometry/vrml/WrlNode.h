#ifndef __WRL_NODE__
#define __WRL_NODE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeField.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

/**
A node of a VRML document: its type, the name `DEF` gave it (if any), and
the fields written in its body, in order. Fields not written take the
default of the declaration (`getValue`). A Script node also has its own
interface declarations; any node body may hold PROTO and ROUTE statements
(VRML 97, A.3), kept in order. A node can be the child of several parents
(`USE`): it belongs to the `WrlDocument`, which deletes it.
*/
class WrlNode {
  private:
    const WrlNodeType *type;
    String defName;
    ArrayList<WrlNodeField> fields;
    ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    ArrayList<WrlStatement> statements;
    int line;

  public:
    WrlNode(
        const WrlNodeType *inType,
        const String &inDefName,
        const ArrayList<WrlNodeField> &inFields,
        const ArrayList<WrlFieldDeclaration> &inInterfaceDeclarations,
        const ArrayList<WrlStatement> &inStatements,
        int inLine);
  private:
    WrlNode(const WrlNode &);
    WrlNode &operator=(const WrlNode &);
  public:

    const WrlNodeType *getType() const;
    const String &getTypeName() const;
    BOOLEAN hasDefName() const;
    const String &getDefName() const;
    /// Line of the type name in the file, 0 for a node not read from text
    int getLine() const;

    int getFieldCount() const;
    const WrlNodeField &getField(int index) const;
    /// The field written with that name (the last one, if written twice), or nullptr
    const WrlNodeField *findField(const String &fieldName) const;

    int getInterfaceDeclarationCount() const;
    const WrlFieldDeclaration &getInterfaceDeclaration(int index) const;

    int getStatementCount() const;
    const WrlStatement &getStatement(int index) const;

    /// The declaration of a field of the type or of the node's own interface
    const WrlFieldDeclaration *findDeclaration(const String &fieldName) const;
    const WrlFieldDeclaration *findEventIn(const String &eventName) const;
    const WrlFieldDeclaration *findEventOut(const String &eventName) const;

    /**
    The value of a field: the one written, or the default of its
    declaration. An unknown value (`isKnown` false) when the field does not
    exist, is `IS`-mapped, or is declared without a value.
    */
    WrlFieldValue getValue(const String &fieldName) const;
};

#endif
