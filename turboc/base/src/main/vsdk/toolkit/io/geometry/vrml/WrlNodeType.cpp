#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"

WrlNodeType::WrlNodeType(
    const String &inName,
    const ArrayList<WrlFieldDeclaration> &inDeclarations,
    const WrlPrototype *inPrototypeRef,
    BOOLEAN inScript):
    name(inName),
    declarations(inDeclarations),
    prototypeRef(inPrototypeRef),
    script(inScript)
{
}

const String &
WrlNodeType::getName() const
{
    return name;
}

int
WrlNodeType::getDeclarationCount() const
{
    return ((int)(declarations.size()));
}

const WrlFieldDeclaration &
WrlNodeType::getDeclaration(int index) const
{
    return declarations.get(index);
}

const WrlFieldDeclaration *
WrlNodeType::findDeclaration(const String &fieldName) const
{
    return findIn(declarations, fieldName);
}

const WrlFieldDeclaration *
WrlNodeType::findEventIn(const String &eventName) const
{
    return findEventInIn(declarations, eventName);
}

const WrlFieldDeclaration *
WrlNodeType::findEventOut(const String &eventName) const
{
    return findEventOutIn(declarations, eventName);
}

const WrlPrototype *
WrlNodeType::getPrototype() const
{
    return prototypeRef;
}

BOOLEAN
WrlNodeType::isBuiltIn() const
{
    return prototypeRef == NULL;
}

BOOLEAN
WrlNodeType::isScript() const
{
    return script;
}

const WrlFieldDeclaration *
WrlNodeType::findIn(const ArrayList<WrlFieldDeclaration> &list, const String &fieldName)
{
    for ( long i = 0; i < list.size(); i++ ) {
        if ( list.get(i).getName().equals(fieldName) ) {
            return &list.get(i);
        }
    }
    return NULL;
}

const WrlFieldDeclaration *
WrlNodeType::findEventInIn(const ArrayList<WrlFieldDeclaration> &list, const String &eventName)
{
    /// BORROW: result of `WrlNodeType::findIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = findIn(list, eventName);
    if ( declarationRef != NULL && declarationRef->receivesEvents() ) {
        return declarationRef;
    }
    if ( eventName.startsWith("set_") ) {
        declarationRef = findIn(list, eventName.substring(4));
        if ( declarationRef != NULL && declarationRef->getAccess() == WRL_EXPOSED_FIELD ) {
            return declarationRef;
        }
    }
    return NULL;
}

const WrlFieldDeclaration *
WrlNodeType::findEventOutIn(const ArrayList<WrlFieldDeclaration> &list, const String &eventName)
{
    /// BORROW: result of `WrlNodeType::findIn`; valid in this function; never deleted here.
    const WrlFieldDeclaration *declarationRef = findIn(list, eventName);
    if ( declarationRef != NULL && declarationRef->sendsEvents() ) {
        return declarationRef;
    }
    const String suffix("_changed");
    if ( eventName.endsWith(suffix) && eventName.length() > suffix.length() ) {
        declarationRef = findIn(list, eventName.substring(0, eventName.length() - suffix.length()));
        if ( declarationRef != NULL && declarationRef->getAccess() == WRL_EXPOSED_FIELD ) {
            return declarationRef;
        }
    }
    return NULL;
}
