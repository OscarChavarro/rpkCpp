/**
Some bsdf component stuff.
*/

#ifndef __BSDF_COMP__
#define __BSDF_COMP__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class BsdfComp {
  public:
    ColorRgb comp[ScatteringComponent::SCATTERING_COMPONENTS];

    BsdfComp();
    ColorRgb &operator[](int index);
    void Clear(const int flags);
    void Fill(const ColorRgb &col, const int flags);
    ColorRgb Sum(const int flags) const;
};

inline BsdfComp::BsdfComp():comp() {}

inline ColorRgb &
BsdfComp::operator[](int index) {
    return comp[index];
}

inline void
BsdfComp::Clear(const int flags = ScatteringComponent::SCATTERING_ALL) {
    for ( int i = 0; i < ScatteringComponent::SCATTERING_COMPONENTS; i++ ) {
        if ( flags & (1 << i) ) {
            comp[i] = ColorRgb(0.0, 0.0, 0.0);
        }
    }
}

inline void
BsdfComp::Fill(const ColorRgb &col, const int flags = ScatteringComponent::SCATTERING_ALL) {
    for ( int i = 0; i < ScatteringComponent::SCATTERING_COMPONENTS; i++ ) {
        if ( flags & (1 << i) ) {
            comp[i] = col;
        }
    }
}

inline ColorRgb
BsdfComp::Sum(const int flags = ScatteringComponent::SCATTERING_ALL) const {
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;

    for ( int i = 0; i < ScatteringComponent::SCATTERING_COMPONENTS; i++ ) {
        if ( flags & (1 << i) ) {
            red = red + comp[i].getR();
            green = green + comp[i].getG();
            blue = blue + comp[i].getB();
        }
    }

    return ColorRgb(red, green, blue);
}

#endif
