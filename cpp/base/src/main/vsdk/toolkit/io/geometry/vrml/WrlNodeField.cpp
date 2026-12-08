#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeField.h"

WrlNodeField::WrlNodeField():
    name(),
    value(),
    isTarget()
{
}

WrlNodeField::WrlNodeField(const java::String &inName, const WrlFieldValue &inValue):
    name(inName),
    value(inValue),
    isTarget()
{
}

WrlNodeField::WrlNodeField(const java::String &inName, const java::String &inIsTarget):
    name(inName),
    value(),
    isTarget(inIsTarget)
{
}

const java::String &
WrlNodeField::getName() const
{
    return name;
}

const WrlFieldValue &
WrlNodeField::getValue() const
{
    return value;
}

bool
WrlNodeField::isMapped() const
{
    return !isTarget.isEmpty();
}

const java::String &
WrlNodeField::getIsTarget() const
{
    return isTarget;
}
