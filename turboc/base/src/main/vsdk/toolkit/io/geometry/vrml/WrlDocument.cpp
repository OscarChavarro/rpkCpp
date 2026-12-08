#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"

const char *const WrlDocument::DEFAULT_HEADER = "#VRML V2.0 utf8";

WrlDocument::WrlDocument(
    const String &inHeader,
    const ArrayList<WrlStatement> &inStatements,
    const ArrayList<WrlNode *> &inNodes,
    const ArrayList<WrlPrototype *> &inPrototypes,
    const ArrayList<WrlRoute *> &inRoutes):
    header(inHeader),
    statements(inStatements),
    nodes(inNodes),
    prototypes(inPrototypes),
    routes(inRoutes)
{
    if ( header.isEmpty() ) {
        header = String(DEFAULT_HEADER);
    }
}

WrlDocument::~WrlDocument()
{
    long i;
    for ( i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( i = 0; i < prototypes.size(); i++ ) {
        delete prototypes.get(i);
    }
}

const String &
WrlDocument::getHeader() const
{
    return header;
}

int
WrlDocument::getStatementCount() const
{
    return ((int)(statements.size()));
}

const WrlStatement &
WrlDocument::getStatement(int index) const
{
    return statements.get(index);
}

int
WrlDocument::getNodeCount() const
{
    return ((int)(nodes.size()));
}

const WrlNode *
WrlDocument::getNode(int index) const
{
    return nodes.get(index);
}

int
WrlDocument::getPrototypeCount() const
{
    return ((int)(prototypes.size()));
}

const WrlPrototype *
WrlDocument::getPrototype(int index) const
{
    return prototypes.get(index);
}

int
WrlDocument::getRouteCount() const
{
    return ((int)(routes.size()));
}

const WrlRoute *
WrlDocument::getRoute(int index) const
{
    return routes.get(index);
}

ArrayList<const WrlNode *>
WrlDocument::getRootNodes() const
{
    ArrayList<const WrlNode *> roots;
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
