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
  private:
    ColorRgb diffuse;
    ColorRgb specular;
    double exponent;

  public:
    MgfMaterialLobe(const ColorRgb &inDiffuse, const ColorRgb &inSpecular, double inExponent);

    const ColorRgb *getDiffuse() const;
    const ColorRgb *getSpecular() const;
    double getExponent() const;
};

inline const ColorRgb *
MgfMaterialLobe::getDiffuse() const {
    return &diffuse;
}

inline const ColorRgb *
MgfMaterialLobe::getSpecular() const {
    return &specular;
}

inline double
MgfMaterialLobe::getExponent() const {
    return exponent;
}

#endif
