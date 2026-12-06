#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialLobe.h"

MgfMaterialLobe::MgfMaterialLobe(const ColorRgb &inDiffuse, const ColorRgb &inSpecular, double inExponent):
    diffuse(inDiffuse),
    specular(inSpecular),
    exponent(inExponent)
{
}
