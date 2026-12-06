#include "vsdk/toolkit/io/mgf/MgfMaterialLobe.h"

MgfMaterialLobe::MgfMaterialLobe(const ColorRgb &inDiffuse, const ColorRgb &inSpecular, double inExponent):
    diffuse(inDiffuse),
    specular(inSpecular),
    exponent(inExponent)
{
}
