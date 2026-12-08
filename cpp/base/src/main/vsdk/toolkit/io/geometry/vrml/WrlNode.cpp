#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

WrlNode::WrlNode(
    const WrlNodeType *inType,
    const java::String &inDefName,
    const java::ArrayList<WrlNodeField> &inFields,
    const java::ArrayList<WrlFieldDeclaration> &inInterfaceDeclarations,
    const java::ArrayList<WrlStatement> &inStatements,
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

const java::String &
WrlNode::getTypeName() const
{
    return type->getName();
}

bool
WrlNode::hasDefName() const
{
    return !defName.isEmpty();
}

const java::String &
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
    return static_cast<int>(fields.size());
}

const WrlNodeField &
WrlNode::getField(int index) const
{
    return fields.get(index);
}

const WrlNodeField *
WrlNode::findField(const java::String &fieldName) const
{
    for ( long i = fields.size() - 1; i >= 0; i-- ) {
        if ( fields.get(i).getName().equals(fieldName) ) {
            return &fields.get(i);
        }
    }
    return nullptr;
}

int
WrlNode::getInterfaceDeclarationCount() const
{
    return static_cast<int>(interfaceDeclarations.size());
}

const WrlFieldDeclaration &
WrlNode::getInterfaceDeclaration(int index) const
{
    return interfaceDeclarations.get(index);
}

int
WrlNode::getStatementCount() const
{
    return static_cast<int>(statements.size());
}

const WrlStatement &
WrlNode::getStatement(int index) const
{
    return statements.get(index);
}

const WrlFieldDeclaration *
WrlNode::findDeclaration(const java::String &fieldName) const
{
    const WrlFieldDeclaration *declaration = type->findDeclaration(fieldName);
    if ( declaration == nullptr ) {
        declaration = WrlNodeType::findIn(interfaceDeclarations, fieldName);
    }
    return declaration;
}

const WrlFieldDeclaration *
WrlNode::findEventIn(const java::String &eventName) const
{
    const WrlFieldDeclaration *declaration = type->findEventIn(eventName);
    if ( declaration == nullptr ) {
        declaration = WrlNodeType::findEventInIn(interfaceDeclarations, eventName);
    }
    return declaration;
}

const WrlFieldDeclaration *
WrlNode::findEventOut(const java::String &eventName) const
{
    const WrlFieldDeclaration *declaration = type->findEventOut(eventName);
    if ( declaration == nullptr ) {
        declaration = WrlNodeType::findEventOutIn(interfaceDeclarations, eventName);
    }
    return declaration;
}

WrlFieldValue
WrlNode::getValue(const java::String &fieldName) const
{
    const WrlNodeField *field = findField(fieldName);
    if ( field != nullptr ) {
        return field->getValue();
    }
    const WrlFieldDeclaration *declaration = findDeclaration(fieldName);
    if ( declaration != nullptr && declaration->hasValue() && !declaration->isMapped() ) {
        return declaration->getValue();
    }
    return WrlFieldValue();
}
