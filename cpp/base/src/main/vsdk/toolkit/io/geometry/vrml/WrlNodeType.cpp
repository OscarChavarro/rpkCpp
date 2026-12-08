#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"

WrlNodeType::WrlNodeType(
    const java::String &inName,
    const java::ArrayList<WrlFieldDeclaration> &inDeclarations,
    const WrlPrototype *inPrototype,
    bool inScript):
    name(inName),
    declarations(inDeclarations),
    prototype(inPrototype),
    script(inScript)
{
}

const java::String &
WrlNodeType::getName() const
{
    return name;
}

int
WrlNodeType::getDeclarationCount() const
{
    return static_cast<int>(declarations.size());
}

const WrlFieldDeclaration &
WrlNodeType::getDeclaration(int index) const
{
    return declarations.get(index);
}

const WrlFieldDeclaration *
WrlNodeType::findDeclaration(const java::String &fieldName) const
{
    return findIn(declarations, fieldName);
}

const WrlFieldDeclaration *
WrlNodeType::findEventIn(const java::String &eventName) const
{
    return findEventInIn(declarations, eventName);
}

const WrlFieldDeclaration *
WrlNodeType::findEventOut(const java::String &eventName) const
{
    return findEventOutIn(declarations, eventName);
}

const WrlPrototype *
WrlNodeType::getPrototype() const
{
    return prototype;
}

bool
WrlNodeType::isBuiltIn() const
{
    return prototype == nullptr;
}

bool
WrlNodeType::isScript() const
{
    return script;
}

const WrlFieldDeclaration *
WrlNodeType::findIn(const java::ArrayList<WrlFieldDeclaration> &list, const java::String &fieldName)
{
    for ( long i = 0; i < list.size(); i++ ) {
        if ( list.get(i).getName().equals(fieldName) ) {
            return &list.get(i);
        }
    }
    return nullptr;
}

const WrlFieldDeclaration *
WrlNodeType::findEventInIn(const java::ArrayList<WrlFieldDeclaration> &list, const java::String &eventName)
{
    const WrlFieldDeclaration *declaration = findIn(list, eventName);
    if ( declaration != nullptr && declaration->receivesEvents() ) {
        return declaration;
    }
    if ( eventName.startsWith("set_") ) {
        declaration = findIn(list, eventName.substring(4));
        if ( declaration != nullptr && declaration->getAccess() == WRL_EXPOSED_FIELD ) {
            return declaration;
        }
    }
    return nullptr;
}

const WrlFieldDeclaration *
WrlNodeType::findEventOutIn(const java::ArrayList<WrlFieldDeclaration> &list, const java::String &eventName)
{
    const WrlFieldDeclaration *declaration = findIn(list, eventName);
    if ( declaration != nullptr && declaration->sendsEvents() ) {
        return declaration;
    }
    const java::String suffix("_changed");
    if ( eventName.endsWith(suffix) && eventName.length() > suffix.length() ) {
        declaration = findIn(list, eventName.substring(0, eventName.length() - suffix.length()));
        if ( declaration != nullptr && declaration->getAccess() == WRL_EXPOSED_FIELD ) {
            return declaration;
        }
    }
    return nullptr;
}
