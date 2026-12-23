#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgbMutable.h"

ColorRgbMutable::ColorRgbMutable(const double inR, const double inG, const double inB) {
    red = inR;
    green = inG;
    blue = inB;
}

void
ColorRgbMutable::abs() {
    red = Math::abs(red);
    green = Math::abs(green);
    blue = Math::abs(blue);
}

void
ColorRgbMutable::arrayCopy(ColorRgbMutable *result, const ColorRgbMutable *source, const char n) {
    for ( int i = 0; i < n; i++ ) {
        result[i] = source[i];
    }
}

void
ColorRgbMutable::arrayAdd(ColorRgbMutable *result, const ColorRgbMutable *source, const char n) {
    for ( int i = 0; i < n; i++ ) {
        result[i].add(result[i], source[i]);
    }
}

void
ColorRgbMutable::arrayClear(ColorRgbMutable *color, const char n) {
    for ( int i = 0; i < n; i++ ) {
        color[i].clear();
    }
}

bool
ColorRgbMutable::isBlack() const {
    return (red > -VSDK::EPSILON && red < VSDK::EPSILON &&
            green > -VSDK::EPSILON && green < VSDK::EPSILON &&
            blue > -VSDK::EPSILON && blue < VSDK::EPSILON);
}

void
ColorRgbMutable::scalarProduct(const ColorRgbMutable s, const ColorRgbMutable t) {
    red = s.red * t.red;
    green = s.green * t.green;
    blue = s.blue * t.blue;
}

void
ColorRgbMutable::selfScalarProduct(const ColorRgbMutable s) {
    red *= s.red;
    green *= s.green;
    blue *= s.blue;
}

void
ColorRgbMutable::add(const ColorRgbMutable s, const ColorRgbMutable t) {
    red = s.red + t.red;
    green = s.green + t.green;
    blue = s.blue + t.blue;
}

void
ColorRgbMutable::addConstant(const ColorRgbMutable s, const double a) {
    red = s.red + a;
    green = s.green + a;
    blue = s.blue + a;
}

void
ColorRgbMutable::subtract(const ColorRgbMutable s, const ColorRgbMutable t) {
    red = s.red - t.red;
    green = s.green - t.green;
    blue = s.blue - t.blue;
}

void
ColorRgbMutable::scaleInverse(const double scale, const ColorRgbMutable s) {
    double a = (scale != 0.0) ? 1.0 / scale : 1.0;
    red = a * s.red;
    green = a * s.green;
    blue = a * s.blue;
}

double
ColorRgbMutable::sumAbsComponents() const {
    return Math::abs(red) + Math::abs(green) + Math::abs(blue);
}

void
ColorRgbMutable::maximum(const ColorRgbMutable s, const ColorRgbMutable t) {
    red = s.red > t.red ? s.red : t.red;
    green = s.green > t.green ? s.green : t.green;
    blue = s.blue > t.blue ? s.blue : t.blue;
}

void
ColorRgbMutable::minimum(const ColorRgbMutable s, const ColorRgbMutable t) {
    red = s.red < t.red ? s.red : t.red;
    green = s.green < t.green ? s.green : t.green;
    blue = s.blue < t.blue ? s.blue : t.blue;
}

double
ColorRgbMutable::average() const {
    return (red + green + blue) / 3.0;
}

void
ColorRgbMutable::interpolateBarycentric(const ColorRgbMutable c0, const ColorRgbMutable c1, const ColorRgbMutable c2, const double u, const double v) {
    red = c0.red + u * (c1.red - c0.red) + v * (c2.red - c0.red);
    green = c0.green + u * (c1.green - c0.green) + v * (c2.green - c0.green);
    blue = c0.blue + u * (c1.blue - c0.blue) + v * (c2.blue - c0.blue);
}

void
ColorRgbMutable::interpolateBiLinear(const ColorRgbMutable c0, const ColorRgbMutable c1, const ColorRgbMutable c2, const ColorRgbMutable c3, const double u, const double v) {
    double c = u * v;
    double bb = u - c;
    double d = v - c;

    red = c0.red + bb * (c1.red - c0.red) + c * (c2.red - c0.red) + d * (c3.red - c0.red);
    green = c0.green + bb * (c1.green - c0.green) + c * (c2.green - c0.green) + d * (c3.green - c0.green);
    blue = c0.blue + bb * (c1.blue - c0.blue) + c * (c2.blue - c0.blue) + d * (c3.blue - c0.blue);
}

void
ColorRgbMutable::clip() {
    if ( red < 0.0 ) {
        red = 0.0;
    } else {
        red = red > 1.0 ? 1.0 : red;
    }

    if ( green < 0.0 ) {
        green = 0.0;
    } else {
        green = green > 1.0 ? 1.0 : green;
    }

    if ( blue < 0.0 ) {
        blue = 0.0;
    } else {
        blue = blue > 1.0 ? 1.0 : blue;
    }
}

void
ColorRgbMutable::print(PrintStream *stream) const {
    if ( stream == NULL ) {
        return;
    }
    stream->printf("%g %g %g", red, green, blue);
}
