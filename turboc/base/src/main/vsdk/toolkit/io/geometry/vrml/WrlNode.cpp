#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

WrlNode::WrlNode(
    const WrlNodeType *inTypeRef,
    const String &inDefName,
    const ArrayList<WrlNodeField> &inFields,
    const ArrayList<WrlFieldDeclaration> &inInterfaceDeclarations,
    const ArrayList<WrlStatement> &inStatements,
    int inLine):
    typeRef(inTypeRef),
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
    return typeRef;
}

const String &
WrlNode::getTypeName() const
{
    return typeRef->getName();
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
    /// BORROW: result of `WrlNodeType::findDeclaration`, result of `WrlNodeType::findIn`; valid in
    /// this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findDeclaration(fieldName);
    if ( declarationRef == NULL ) {
        declarationRef = WrlNodeType::findIn(interfaceDeclarations, fieldName);
    }
    return declarationRef;
}

const WrlFieldDeclaration *
WrlNode::findEventIn(const String &eventName) const
{
    /// BORROW: result of `WrlNodeType::findEventIn`, result of `WrlNodeType::findEventInIn`; valid
    /// in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findEventIn(eventName);
    if ( declarationRef == NULL ) {
        declarationRef = WrlNodeType::findEventInIn(interfaceDeclarations, eventName);
    }
    return declarationRef;
}

const WrlFieldDeclaration *
WrlNode::findEventOut(const String &eventName) const
{
    /// BORROW: result of `WrlNodeType::findEventOut`, result of `WrlNodeType::findEventOutIn`;
    /// valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = typeRef->findEventOut(eventName);
    if ( declarationRef == NULL ) {
        declarationRef = WrlNodeType::findEventOutIn(interfaceDeclarations, eventName);
    }
    return declarationRef;
}

WrlFieldValue
WrlNode::getValue(const String &fieldName) const
{
    /// BORROW: result of `WrlNode::findField`; valid in this function; never deleted here.
    const WrlNodeField *fieldRef = findField(fieldName);
    if ( fieldRef != NULL ) {
        return fieldRef->getValue();
    }
    /// BORROW: result of `WrlNode::findDeclaration`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = findDeclaration(fieldName);
    if ( declarationRef != NULL && declarationRef->hasValue() && !declarationRef->isMapped() ) {
        return declarationRef->getValue();
    }
    return WrlFieldValue();
}
