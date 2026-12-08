#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

WrlStatement::WrlStatement():
    kind(WRL_NODE_STATEMENT),
    node(NULL),
    prototype(NULL),
    route(NULL)
{
}

WrlStatement::WrlStatement(
    WrlStatementKind inKind,
    const WrlNode *inNode,
    const WrlPrototype *inPrototype,
    const WrlRoute *inRoute):
    kind(inKind),
    node(inNode),
    prototype(inPrototype),
    route(inRoute)
{
}

WrlStatement
WrlStatement::ofNode(const WrlNode *node)
{
    return WrlStatement(WRL_NODE_STATEMENT, node, NULL, NULL);
}

WrlStatement
WrlStatement::ofPrototype(const WrlPrototype *prototype)
{
    return WrlStatement(WRL_PROTO_STATEMENT, NULL, prototype, NULL);
}

WrlStatement
WrlStatement::ofRoute(const WrlRoute *route)
{
    return WrlStatement(WRL_ROUTE_STATEMENT, NULL, NULL, route);
}

WrlStatementKind
WrlStatement::getKind() const
{
    return kind;
}

const WrlNode *
WrlStatement::getNode() const
{
    return node;
}

const WrlPrototype *
WrlStatement::getPrototype() const
{
    return prototype;
}

const WrlRoute *
WrlStatement::getRoute() const
{
    return route;
}
