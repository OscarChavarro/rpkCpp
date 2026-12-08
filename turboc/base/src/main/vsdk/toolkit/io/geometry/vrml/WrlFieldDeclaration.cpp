#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration.h"

const char *const WrlFieldDeclaration::ACCESS_NAMES[] = {
    "field", "exposedField", "eventIn", "eventOut"
};

WrlFieldDeclaration::WrlFieldDeclaration():
    access(WRL_FIELD),
    type(WRL_UNKNOWN_FIELD_TYPE),
    name(),
    withValue(FALSE),
    value(),
    isTarget()
{
}

WrlFieldDeclaration::WrlFieldDeclaration(
    WrlFieldAccess inAccess,
    WrlFieldTypeId inType,
    const String &inName,
    BOOLEAN inWithValue,
    const WrlFieldValue &inValue,
    const String &inIsTarget):
    access(inAccess),
    type(inType),
    name(inName),
    withValue(inWithValue),
    value(inValue),
    isTarget(inIsTarget)
{
}

WrlFieldAccess
WrlFieldDeclaration::getAccess() const
{
    return access;
}

WrlFieldTypeId
WrlFieldDeclaration::getType() const
{
    return type;
}

const String &
WrlFieldDeclaration::getName() const
{
    return name;
}

BOOLEAN
WrlFieldDeclaration::hasValue() const
{
    return withValue;
}

const WrlFieldValue &
WrlFieldDeclaration::getValue() const
{
    return value;
}

BOOLEAN
WrlFieldDeclaration::isMapped() const
{
    return !isTarget.isEmpty();
}

const String &
WrlFieldDeclaration::getIsTarget() const
{
    return isTarget;
}

BOOLEAN
WrlFieldDeclaration::holdsValue() const
{
    return access == WRL_FIELD || access == WRL_EXPOSED_FIELD;
}

BOOLEAN
WrlFieldDeclaration::receivesEvents() const
{
    return access == WRL_EVENT_IN || access == WRL_EXPOSED_FIELD;
}

BOOLEAN
WrlFieldDeclaration::sendsEvents() const
{
    return access == WRL_EVENT_OUT || access == WRL_EXPOSED_FIELD;
}

const char *
WrlFieldDeclaration::getAccessName(WrlFieldAccess access)
{
    return ACCESS_NAMES[access];
}
