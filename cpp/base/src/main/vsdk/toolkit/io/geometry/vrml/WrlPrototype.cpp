#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototype.h"

WrlPrototype::WrlPrototype(
    const java::String &name,
    const java::ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
    const java::ArrayList<WrlStatement> &inBody,
    int inLine):
    nodeType(name, interfaceDeclarations, this, false),
    external(false),
    body(inBody),
    urls(),
    line(inLine)
{
}

WrlPrototype::WrlPrototype(
    const java::String &name,
    const java::ArrayList<WrlFieldDeclaration> &interfaceDeclarations,
    const java::ArrayList<java::String> &inUrls,
    int inLine):
    nodeType(name, interfaceDeclarations, this, false),
    external(true),
    body(),
    urls(inUrls),
    line(inLine)
{
}

const java::String &
WrlPrototype::getName() const
{
    return nodeType.getName();
}

const WrlNodeType *
WrlPrototype::getNodeType() const
{
    return &nodeType;
}

bool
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
    return static_cast<int>(body.size());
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
    return nullptr;
}

int
WrlPrototype::getUrlCount() const
{
    return static_cast<int>(urls.size());
}

const java::String &
WrlPrototype::getUrl(int index) const
{
    return urls.get(index);
}
