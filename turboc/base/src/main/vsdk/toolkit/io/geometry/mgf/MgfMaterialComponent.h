#ifndef __MGF_MATERIAL_COMPONENT__
#define __MGF_MATERIAL_COMPONENT__

#include "vsdk/toolkit/io/geometry/mgf/MgfColor.h"

/**
One component of an MGF material ("rd", "td", "ed", "rs" or "ts"): its
photometric value (a reflectance or transmittance from 0 to 1, or an
emittance in lumens / m^2), the color it was given with, and for "rs" and
"ts" the roughness (0 for the other components)
*/
class MgfMaterialComponent {
  private:
    double value;
    MgfColor color;
    double roughness;

  public:
    // Zero, of the default color
    MgfMaterialComponent();
    MgfMaterialComponent(double inValue, const MgfColor &inColor, double inRoughness);

    double getValue() const;
    const MgfColor &getColor() const;
    double getRoughness() const;
};

#endif
