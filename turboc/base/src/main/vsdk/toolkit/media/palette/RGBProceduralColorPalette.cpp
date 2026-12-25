#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBProceduralColorPalette.h"
RGBProceduralColorPalette::RGBProceduralColorPalette() : RGBColorPalette() {
    pure = TRUE;
}

RGBProceduralColorPalette::~RGBProceduralColorPalette() {
}

int RGBProceduralColorPalette::selectNearestIndexToRgb(const ColorRgb& c) const {
    return RGBColorPalette::selectNearestIndexToRgb(c);
}

void RGBProceduralColorPalette::setColorAt(int i, ColorRgb* cRef) {
    pure = FALSE;
    RGBColorPalette::setColorAt(i, cRef);
}

void RGBProceduralColorPalette::setColorAt(int i, double r, double g, double b) {
    pure = FALSE;
    RGBColorPalette::setColorAt(i, r, g, b);
}

void RGBProceduralColorPalette::addColor(ColorRgb* cRef) {
    pure = FALSE;
    RGBColorPalette::addColor(cRef);
}

void RGBProceduralColorPalette::addColor(double r, double g, double b) {
    pure = FALSE;
    RGBColorPalette::addColor(r, g, b);
}

const Class RGBProceduralColorPalette::CLASS = { "RGBProceduralColorPalette", &RGBColorPalette::CLASS };

const Class *
RGBProceduralColorPalette::getClass() const
{
    return &CLASS;
}
