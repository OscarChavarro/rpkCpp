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
    /// ARENA: node of the document tables; deleted with its `WrlDocument`; null for other
    /// statements.
    const WrlNode *nodeRef;
    /// ARENA: prototype of the document tables; deleted with its `WrlDocument`; null for other
    /// statements.
    const WrlPrototype *prototypeRef;
    /// ARENA: route of the document tables; deleted with its `WrlDocument`; null for other
    /// statements.
    const WrlRoute *routeRef;

    /// ARENA: `inNodeRef`: node of the document tables; deleted with its `WrlDocument`; may be
    /// null.
    /// ARENA: `inPrototypeRef`: prototype of the document tables; deleted with its `WrlDocument`;
    /// may be null.
    /// ARENA: `inRouteRef`: route of the document tables; deleted with its `WrlDocument`; may be
    /// null.
    WrlStatement(WrlStatementKind inKind, const WrlNode *inNodeRef, const WrlPrototype *inPrototypeRef,
        const WrlRoute *inRouteRef);

  public:
    // Only used by ArrayList
    WrlStatement();

    /// ARENA: `nodeRef`: node of the document tables; deleted with its `WrlDocument`.
    static WrlStatement ofNode(const WrlNode *nodeRef);
    /// ARENA: `prototypeRef`: prototype of the document tables; deleted with its `WrlDocument`.
    static WrlStatement ofPrototype(const WrlPrototype *prototypeRef);
    /// ARENA: `routeRef`: route of the document tables; deleted with its `WrlDocument`.
    static WrlStatement ofRoute(const WrlRoute *routeRef);

    WrlStatementKind getKind() const;
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`; may be null.
    const WrlNode *getNode() const;
    /// ARENA (return): prototype of the document tables; deleted with its `WrlDocument`; may be
    /// null.
    const WrlPrototype *getPrototype() const;
    /// ARENA (return): route of the document tables; deleted with its `WrlDocument`; may be null.
    const WrlRoute *getRoute() const;
};

#endif
