#ifndef __WRL_STATEMENT__
#define __WRL_STATEMENT__

#include "vsdk/toolkit/common/VSDK.h"

class WrlNode;
class WrlPrototype;
class WrlRoute;

enum WrlStatementKind {
    WRL_NODE_STATEMENT,
    WRL_PROTO_STATEMENT,
    WRL_ROUTE_STATEMENT
};

/**
One statement of a VRML file, of a PROTO body or of a node body, in the
order it was written: a node (a root node, or a `USE` of one), a PROTO or
EXTERNPROTO declaration, or a ROUTE. The objects belong to the
`WrlDocument`.
*/
class WrlStatement {
  private:
    WrlStatementKind kind;
    const WrlNode *node;
    const WrlPrototype *prototype;
    const WrlRoute *route;

    WrlStatement(WrlStatementKind inKind, const WrlNode *inNode, const WrlPrototype *inPrototype,
        const WrlRoute *inRoute);

  public:
    // Only used by ArrayList
    WrlStatement();

    static WrlStatement ofNode(const WrlNode *node);
    static WrlStatement ofPrototype(const WrlPrototype *prototype);
    static WrlStatement ofRoute(const WrlRoute *route);

    WrlStatementKind getKind() const;
    const WrlNode *getNode() const;
    const WrlPrototype *getPrototype() const;
    const WrlRoute *getRoute() const;
};

#endif
