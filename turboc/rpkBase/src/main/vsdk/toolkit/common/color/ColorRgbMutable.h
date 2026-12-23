#ifndef __COLOR_MUTABLE__
#define __COLOR_MUTABLE__

#include "java/io/PrintStream.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class ColorRgbMutable {
  private:
    double red;
    double green;
    double blue;

  public:
    ColorRgbMutable();
    ColorRgbMutable(double inR, double inG, double inB);
    ColorRgbMutable(const ColorRgb &c);

    // C++98 has no explicit conversion operators; the cpp port's
    // `explicit operator ColorRgb()` is implicit here
    operator ColorRgb() const;

    double getRed() const;
    double getGreen() const;
    double getBlue() const;

    void clear();
    bool isBlack() const;
    void scaledCopy(double a, ColorRgbMutable c);
    void scale(double a);
    void scalarProduct(ColorRgbMutable s, ColorRgbMutable t);
    void selfScalarProduct(ColorRgbMutable s);
    void scalarProductScaled(ColorRgbMutable s, double a, ColorRgbMutable t);
    void add(ColorRgbMutable s, ColorRgbMutable t);
    void addScaled(ColorRgbMutable s, double a, ColorRgbMutable t);
    void addConstant(ColorRgbMutable s, double a);
    void subtract(ColorRgbMutable s, ColorRgbMutable t);
    void divide(ColorRgbMutable s, ColorRgbMutable t);
    void scaleInverse(double scale, ColorRgbMutable s);
    double maximumComponent() const;
    double sumAbsComponents() const;
    void abs();
    void maximum(ColorRgbMutable s, ColorRgbMutable t);
    void minimum(ColorRgbMutable s, ColorRgbMutable t);
    double average() const;
    void interpolateBarycentric(ColorRgbMutable c0, ColorRgbMutable c1, ColorRgbMutable c2, double u, double v);
    void interpolateBiLinear(ColorRgbMutable c0, ColorRgbMutable c1, ColorRgbMutable c2, ColorRgbMutable c3, double u, double v);
    void clip();
    void print(PrintStream *stream) const;

    static void arrayCopy(ColorRgbMutable *result, const ColorRgbMutable *source, char n);
    static void arrayAdd(ColorRgbMutable *result, const ColorRgbMutable *source, char n);
    static void arrayClear(ColorRgbMutable *color, char n);
};

inline
ColorRgbMutable::ColorRgbMutable(const ColorRgb &c) : red((double)c.getR()), green((double)c.getG()), blue((double)c.getB()) {
}

inline
ColorRgbMutable::operator ColorRgb() const {
    return ColorRgb(red, green, blue);
}

inline double
ColorRgbMutable::getRed() const {
    return red;
}

inline double
ColorRgbMutable::getGreen() const {
    return green;
}

inline double
ColorRgbMutable::getBlue() const {
    return blue;
}

inline ColorRgbMutable::ColorRgbMutable() {
    red = 0;
    green = 0;
    blue = 0;
}

inline void
ColorRgbMutable::addScaled(const ColorRgbMutable s, const double a, const ColorRgbMutable t) {
    red = s.red + a * t.red;
    green = s.green + a * t.green;
    blue = s.blue + a * t.blue;
}

inline void
ColorRgbMutable::clear() {
    red = 0;
    green = 0;
    blue = 0;
}

inline void
ColorRgbMutable::scale(const double a) {
    red *= a;
    green *= a;
    blue *= a;
}

inline double
ColorRgbMutable::maximumComponent() const {
    if ( red > green ) {
        return red > blue ? red : blue;
    } else {
        return green > blue ? green : blue;
    }
}

inline void
ColorRgbMutable::scaledCopy(const double a, const ColorRgbMutable c) {
    red = a * c.red;
    green = a * c.green;
    blue = a * c.blue;
}

inline void
ColorRgbMutable::divide(const ColorRgbMutable s, const ColorRgbMutable t) {
    red = (t.red != 0.0) ? s.red / t.red : s.red;
    green = (t.green != 0.0) ? s.green / t.green : s.green;
    blue = (t.blue != 0.0) ? s.blue / t.blue : s.blue;
}

inline void
ColorRgbMutable::scalarProductScaled(const ColorRgbMutable s, const double a, const ColorRgbMutable t) {
    red = s.red * a * t.red;
    green = s.green * a * t.green;
    blue = s.blue * a * t.blue;
}

#endif
