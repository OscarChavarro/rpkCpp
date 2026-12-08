#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"

WrlStatement::WrlStatement():
    kind(WRL_NODE_STATEMENT),
    node(nullptr),
    prototype(nullptr),
    route(nullptr)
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
    return WrlStatement(WRL_NODE_STATEMENT, node, nullptr, nullptr);
}

WrlStatement
WrlStatement::ofPrototype(const WrlPrototype *prototype)
{
    return WrlStatement(WRL_PROTO_STATEMENT, nullptr, prototype, nullptr);
}

WrlStatement
WrlStatement::ofRoute(const WrlRoute *route)
{
    return WrlStatement(WRL_ROUTE_STATEMENT, nullptr, nullptr, route);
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
