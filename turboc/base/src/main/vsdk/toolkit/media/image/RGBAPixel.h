#ifndef __RGBA_PIXEL__
#define __RGBA_PIXEL__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/MediaEntity.h"
/**
Respect to data representation:

The `r`, `g`, `b` and `a` class attributes represent red, green, blue and
alpha components in a color specification, with values in the range
[0, 255], for use in color raster systems.

The attributes are private. The getters and setters are defined here, inside the class,
so the compiler expands them inline and the algorithms that visit all the pixels of an
image do not pay for the encapsulation.
*/
class RGBAPixel : public MediaEntity {

private:
    char r;
    char g;
    char b;
    char a;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    RGBAPixel() : r(0), g(0), b(0), a(0) {}
    RGBAPixel(char r_, char g_, char b_, char a_) : r(r_), g(g_), b(b_), a(a_) {}
    RGBAPixel(const RGBAPixel& other) : r(other.r), g(other.g), b(other.b), a(other.a) {}

    ~RGBAPixel() {}

    void setR(char r_) { this->r = r_; }
    char getR() const { return r; }

    void setG(char g_) { this->g = g_; }
    char getG() const { return g; }

    void setB(char b_) { this->b = b_; }
    char getB() const { return b; }

    void setA(char a_) { this->a = a_; }
    char getA() const { return a; }

    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
};

#endif
