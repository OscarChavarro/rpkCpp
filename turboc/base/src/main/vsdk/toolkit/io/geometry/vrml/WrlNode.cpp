#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

WrlNode::WrlNode(
    const WrlNodeType *inType,
    const String &inDefName,
    const ArrayList<WrlNodeField> &inFields,
    const ArrayList<WrlFieldDeclaration> &inInterfaceDeclarations,
    const ArrayList<WrlStatement> &inStatements,
    int inLine):
    type(inType),
    defName(inDefName),
    fields(inFields),
    interfaceDeclarations(inInterfaceDeclarations),
    statements(inStatements),
    line(inLine)
{
}

const WrlNodeType *
WrlNode::getType() const
{
    return type;
}

const String &
WrlNode::getTypeName() const
{
    return type->getName();
}

BOOLEAN
WrlNode::hasDefName() const
{
    return !defName.isEmpty();
}

const String &
WrlNode::getDefName() const
{
    return defName;
}

int
WrlNode::getLine() const
{
    return line;
}

int
WrlNode::getFieldCount() const
{
    return ((int)(fields.size()));
}

const WrlNodeField &
WrlNode::getField(int index) const
{
    return fields.get(index);
}

const WrlNodeField *
WrlNode::findField(const String &fieldName) const
{
    for ( long i = fields.size() - 1; i >= 0; i-- ) {
        if ( fields.get(i).getName().equals(fieldName) ) {
            return &fields.get(i);
        }
    }
    return NULL;
}

int
WrlNode::getInterfaceDeclarationCount() const
{
    return ((int)(interfaceDeclarations.size()));
}

const WrlFieldDeclaration &
WrlNode::getInterfaceDeclaration(int index) const
{
    return interfaceDeclarations.get(index);
}

int
WrlNode::getStatementCount() const
{
    return ((int)(statements.size()));
}

const WrlStatement &
WrlNode::getStatement(int index) const
{
    return statements.get(index);
}

const WrlFieldDeclaration *
WrlNode::findDeclaration(const String &fieldName) const
{
    const WrlFieldDeclaration *declaration = type->findDeclaration(fieldName);
    if ( declaration == NULL ) {
        declaration = WrlNodeType::findIn(interfaceDeclarations, fieldName);
    }
    return declaration;
}

const WrlFieldDeclaration *
WrlNode::findEventIn(const String &eventName) const
{
    const WrlFieldDeclaration *declaration = type->findEventIn(eventName);
    if ( declaration == NULL ) {
        declaration = WrlNodeType::findEventInIn(interfaceDeclarations, eventName);
    }
    return declaration;
}

const WrlFieldDeclaration *
WrlNode::findEventOut(const String &eventName) const
{
    const WrlFieldDeclaration *declaration = type->findEventOut(eventName);
    if ( declaration == NULL ) {
        declaration = WrlNodeType::findEventOutIn(interfaceDeclarations, eventName);
    }
    return declaration;
}

WrlFieldValue
WrlNode::getValue(const String &fieldName) const
{
    const WrlNodeField *field = findField(fieldName);
    if ( field != NULL ) {
        return field->getValue();
    }
    const WrlFieldDeclaration *declaration = findDeclaration(fieldName);
    if ( declaration != NULL && declaration->hasValue() && !declaration->isMapped() ) {
        return declaration->getValue();
    }
    return WrlFieldValue();
}
