#ifndef __MGF_MATERIAL_LOBE__
#define __MGF_MATERIAL_LOBE__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
A Phong lobe as the MGF reader converts it: diffuse and specular colors in
the RGB color space of the reader, and the specular exponent. This port has
no VITRAL PhongLobe yet; this takes its place until the port moves to the
VITRAL material model of the C++ port.
*/
class MgfMaterialLobe {
  public:
    MgfMaterialLobe(const ColorRgb &inDiffuse, const ColorRgb &inSpecular, double inExponent);

    const ColorRgb *getDiffuse() const { return &diffuse; }
    const ColorRgb *getSpecular() const { return &specular; }
    double getExponent() const { return exponent; }

  private:
    ColorRgb diffuse;
    ColorRgb specular;
    double exponent;
};

#endif
