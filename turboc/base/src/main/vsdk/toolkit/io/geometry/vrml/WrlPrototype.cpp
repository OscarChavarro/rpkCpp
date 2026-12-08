#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototype.h"

WrlPrototype::WrlPrototype(
    const String &name,
    const ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
    const ArrayList<WrlStatement> &inBody,
    int inLine):
    nodeType(name, interfaceDeclarations, this, FALSE),
    external(FALSE),
    body(inBody),
    urls(),
    line(inLine)
{
}

WrlPrototype::WrlPrototype(
    const String &name,
    const ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
    const ArrayList<String> &inUrls,
    int inLine):
    nodeType(name, interfaceDeclarations, this, FALSE),
    external(TRUE),
    body(),
    urls(inUrls),
    line(inLine)
{
}

const String &
WrlPrototype::getName() const
{
    return nodeType.getName();
}

const WrlNodeType *
WrlPrototype::getNodeType() const
{
    return &nodeType;
}

BOOLEAN
WrlPrototype::isExternal() const
{
    return external;
}

int
WrlPrototype::getLine() const
{
    return line;
}

int
WrlPrototype::getBodyStatementCount() const
{
    return ((int)(body.size()));
}

const WrlStatement &
WrlPrototype::getBodyStatement(int index) const
{
    return body.get(index);
}

const WrlNode *
WrlPrototype::getFirstNode() const
{
    for ( long i = 0; i < body.size(); i++ ) {
        if ( body.get(i).getKind() == WRL_NODE_STATEMENT ) {
            return body.get(i).getNode();
        }
    }
    return NULL;
}

int
WrlPrototype::getUrlCount() const
{
    return ((int)(urls.size()));
}

const String &
WrlPrototype::getUrl(int index) const
{
    return urls.get(index);
}
