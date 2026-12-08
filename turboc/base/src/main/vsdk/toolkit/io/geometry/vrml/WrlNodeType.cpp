#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"

WrlNodeType::WrlNodeType(
    const String &inName,
    const ArrayList<WrlFieldDeclaration> &inDeclarations,
    const WrlPrototype *inPrototype,
    BOOLEAN inScript):
    name(inName),
    declarations(inDeclarations),
    prototype(inPrototype),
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
    return prototype;
}

BOOLEAN
WrlNodeType::isBuiltIn() const
{
    return prototype == NULL;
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
    const WrlFieldDeclaration *declaration = findIn(list, eventName);
    if ( declaration != NULL && declaration->receivesEvents() ) {
        return declaration;
    }
    if ( eventName.startsWith("set_") ) {
        declaration = findIn(list, eventName.substring(4));
        if ( declaration != NULL && declaration->getAccess() == WRL_EXPOSED_FIELD ) {
            return declaration;
        }
    }
    return NULL;
}

const WrlFieldDeclaration *
WrlNodeType::findEventOutIn(const ArrayList<WrlFieldDeclaration> &list, const String &eventName)
{
    const WrlFieldDeclaration *declaration = findIn(list, eventName);
    if ( declaration != NULL && declaration->sendsEvents() ) {
        return declaration;
    }
    const String suffix("_changed");
    if ( eventName.endsWith(suffix) && eventName.length() > suffix.length() ) {
        declaration = findIn(list, eventName.substring(0, eventName.length() - suffix.length()));
        if ( declaration != NULL && declaration->getAccess() == WRL_EXPOSED_FIELD ) {
            return declaration;
        }
    }
    return NULL;
}
