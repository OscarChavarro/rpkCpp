#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeField.h"

WrlNodeField::WrlNodeField():
    name(),
    value(),
    isTarget()
{
}

WrlNodeField::WrlNodeField(const String &inName, const WrlFieldValue &inValue):
    name(inName),
    value(inValue),
    isTarget()
{
}

WrlNodeField::WrlNodeField(const String &inName, const String &inIsTarget):
    name(inName),
    value(),
    isTarget(inIsTarget)
{
}

const String &
WrlNodeField::getName() const
{
    return name;
}

const WrlFieldValue &
WrlNodeField::getValue() const
{
    return value;
}

BOOLEAN
WrlNodeField::isMapped() const
{
    return !isTarget.isEmpty();
}

const String &
WrlNodeField::getIsTarget() const
{
    return isTarget;
}
