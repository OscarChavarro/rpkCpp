#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

WrlStatement::WrlStatement():
    kind(WRL_NODE_STATEMENT),
    nodeRef(NULL),
    prototypeRef(NULL),
    routeRef(NULL)
{
}

WrlStatement::WrlStatement(
    WrlStatementKind inKind,
    const WrlNode *inNodeRef,
    const WrlPrototype *inPrototypeRef,
    const WrlRoute *inRouteRef):
    kind(inKind),
    nodeRef(inNodeRef),
    prototypeRef(inPrototypeRef),
    routeRef(inRouteRef)
{
}

WrlStatement
WrlStatement::ofNode(const WrlNode *nodeRef)
{
    return WrlStatement(WRL_NODE_STATEMENT, nodeRef, NULL, NULL);
}

WrlStatement
WrlStatement::ofPrototype(const WrlPrototype *prototypeRef)
{
    return WrlStatement(WRL_PROTO_STATEMENT, NULL, prototypeRef, NULL);
}

WrlStatement
WrlStatement::ofRoute(const WrlRoute *routeRef)
{
    return WrlStatement(WRL_ROUTE_STATEMENT, NULL, NULL, routeRef);
}

WrlStatementKind
WrlStatement::getKind() const
{
    return kind;
}

const WrlNode *
WrlStatement::getNode() const
{
    return nodeRef;
}

const WrlPrototype *
WrlStatement::getPrototype() const
{
    return prototypeRef;
}

const WrlRoute *
WrlStatement::getRoute() const
{
    return routeRef;
}
