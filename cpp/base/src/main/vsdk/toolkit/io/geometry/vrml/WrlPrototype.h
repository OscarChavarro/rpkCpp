#ifndef __WRL_PROTOTYPE__
#define __WRL_PROTOTYPE__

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
    bool external;
    java::ArrayList<WrlStatement> body;
    java::ArrayList<java::String> urls;
    int line;

  public:
    /// A PROTO
    WrlPrototype(
        const java::String &name,
        const java::ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
        const java::ArrayList<WrlStatement> &inBody,
        int inLine);
    /// An EXTERNPROTO
    WrlPrototype(
        const java::String &name,
        const java::ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
        const java::ArrayList<java::String> &inUrls,
        int inLine);
    WrlPrototype(const WrlPrototype &) = delete;
    WrlPrototype &operator=(const WrlPrototype &) = delete;

    const java::String &getName() const;
    const WrlNodeType *getNodeType() const;
    bool isExternal() const;
    int getLine() const;

    int getBodyStatementCount() const;
    const WrlStatement &getBodyStatement(int index) const;
    /// The first node of the body, or nullptr (always for an EXTERNPROTO)
    const WrlNode *getFirstNode() const;

    int getUrlCount() const;
    const java::String &getUrl(int index) const;
};

#endif
