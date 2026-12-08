#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"

const char *const WrlDocument::DEFAULT_HEADER = "#VRML V2.0 utf8";

WrlDocument::WrlDocument(
    const java::String &inHeader,
    const java::ArrayList<WrlStatement> &inStatements,
    const java::ArrayList<WrlNode *> &inNodes,
    const java::ArrayList<WrlPrototype *> &inPrototypes,
    const java::ArrayList<WrlRoute *> &inRoutes):
    header(inHeader.isEmpty() ? java::String(DEFAULT_HEADER) : inHeader),
    statements(inStatements),
    nodes(inNodes),
    prototypes(inPrototypes),
    routes(inRoutes)
{
}

WrlDocument::~WrlDocument()
{
    for ( long i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( long i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( long i = 0; i < prototypes.size(); i++ ) {
        delete prototypes.get(i);
    }
}

const java::String &
WrlDocument::getHeader() const
{
    return header;
}

int
WrlDocument::getStatementCount() const
{
    return static_cast<int>(statements.size());
}

const WrlStatement &
WrlDocument::getStatement(int index) const
{
    return statements.get(index);
}

int
WrlDocument::getNodeCount() const
{
    return static_cast<int>(nodes.size());
}

const WrlNode *
WrlDocument::getNode(int index) const
{
    return nodes.get(index);
}

int
WrlDocument::getPrototypeCount() const
{
    return static_cast<int>(prototypes.size());
}

const WrlPrototype *
WrlDocument::getPrototype(int index) const
{
    return prototypes.get(index);
}

int
WrlDocument::getRouteCount() const
{
    return static_cast<int>(routes.size());
}

const WrlRoute *
WrlDocument::getRoute(int index) const
{
    return routes.get(index);
}

java::ArrayList<const WrlNode *>
WrlDocument::getRootNodes() const
{
    java::ArrayList<const WrlNode *> roots;
    for ( long i = 0; i < statements.size(); i++ ) {
        if ( statements.get(i).getKind() == WRL_NODE_STATEMENT ) {
            roots.add(statements.get(i).getNode());
        }
    }
    return roots;
}

const char *
WrlDocument::getDefaultHeader()
{
    return DEFAULT_HEADER;
}
