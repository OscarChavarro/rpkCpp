#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialComponent.h"

MgfMaterialComponent::MgfMaterialComponent():
    value(0.0),
    color(MgfColor::getDefault()),
    roughness(0.0)
{
}

MgfMaterialComponent::MgfMaterialComponent(double inValue, const MgfColor &inColor, double inRoughness):
    value(inValue),
    color(inColor),
    roughness(inRoughness)
{
}

double
MgfMaterialComponent::getValue() const {
    return value;
}

const MgfColor &
MgfMaterialComponent::getColor() const {
    return color;
}

double
MgfMaterialComponent::getRoughness() const {
    return roughness;
}
