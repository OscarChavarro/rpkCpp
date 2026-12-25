#ifndef __RGB_PIXEL__
#define __RGB_PIXEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/MediaEntity.h"
/**
Respect to data representation:

The `r`, `g`, and `b` class attributes represent red, green and blue
components in a color specification, with values in the range
[0, 255], for use in color raster systems.

The attributes are private. The getters and setters are defined here, inside the class,
so the compiler expands them inline and the algorithms that visit all the pixels of an
image do not pay for the encapsulation.
*/
class RGBPixel : public MediaEntity {

private:
    /// The red component of this RGBPixel
    char r;

    /// The green component of this RGBPixel
    char g;

    /// The blue component of this RGBPixel
    char b;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    RGBPixel() : r(0), g(0), b(0) {}
    RGBPixel(char r_, char g_, char b_) : r(r_), g(g_), b(b_) {}
    RGBPixel(const RGBPixel& other) : r(other.r), g(other.g), b(other.b) {}

    ~RGBPixel() {}

    void setR(char r_) { this->r = r_; }
    char getR() const { return r; }

    void setG(char g_) { this->g = g_; }
    char getG() const { return g; }

    void setB(char b_) { this->b = b_; }
    char getB() const { return b; }

    void importFromColorRgb(const class ColorRgb& c);

    BOOLEAN isBlack() const {
        return r == 0 && g == 0 && b == 0;
    }

    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
};

#endif
