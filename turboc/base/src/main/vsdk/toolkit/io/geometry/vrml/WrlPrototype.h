#ifndef __WRL_PROTOTYPE__
#define __WRL_PROTOTYPE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

class WrlNode;

/**
A PROTO (a node type defined by an interface and a body, VRML 97, 4.8) or
an EXTERNPROTO (an interface and the URLs where its PROTO is defined, 4.9).
It owns the node type it defines. The first node of a PROTO body gives the
type of the prototype and is the only one that is drawn.
*/
class WrlPrototype {
  private:
    WrlNodeType nodeType;
    BOOLEAN external;
    ArrayList<WrlStatement> body;
    ArrayList<String> urls;
    int line;

  public:
    /// A PROTO
    WrlPrototype(
        const String &name,
        const ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
        const ArrayList<WrlStatement> &inBody,
        int inLine);
    /// An EXTERNPROTO
    WrlPrototype(
        const String &name,
        const ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
        const ArrayList<String> &inUrls,
        int inLine);
  private:
    WrlPrototype(const WrlPrototype &);
    WrlPrototype &operator=(const WrlPrototype &);
  public:

    const String &getName() const;
    /// BORROW (return): type held by value in this prototype; valid while it lives; never deleted
    /// by the caller.
    const WrlNodeType *getNodeType() const;
    BOOLEAN isExternal() const;
    int getLine() const;

    int getBodyStatementCount() const;
    const WrlStatement &getBodyStatement(int index) const;
    /// The first node of the body, or nullptr (always for an EXTERNPROTO)
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`; may be null.
    const WrlNode *getFirstNode() const;

    int getUrlCount() const;
    const String &getUrl(int index) const;
};

#endif
