#ifndef __VECTOR_2_DI__
#define __VECTOR_2_DI__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A point or a direction in the plane with integer coordinates.

The class does not know the unit of its coordinates: they can be the units
of a grid, the units of a map or fixed point numbers. The operations only
add, subtract and scale by an integer, in `int` arithmetic, so they give the
same result whatever the unit is.

C++ port note: the coordinates are long numbers (the int of 32 bits of the
cpp port; Turbo C++ 3.0 has an int of 16 bits), so that they can be fixed
point numbers of 32 bits. hashCode wraps in 32 bits as the cpp port does.
*/
class Vector2Di {
    long x_;
    long y_;

    static long wrap32(unsigned long bits)
    {
        bits &= 0xFFFFFFFFUL;
        return bits >= 0x80000000UL ? -((long)(0xFFFFFFFFUL - bits)) - 1L : (long)bits;
    }

public:
    inline Vector2Di() : x_(0), y_(0) {}
    inline Vector2Di(long x, long y) : x_(x), y_(y) {}

    inline long x() const { return x_; }
    inline long y() const { return y_; }
    inline Vector2Di withX(long nx) const { return Vector2Di(nx, y_); }
    inline Vector2Di withY(long ny) const { return Vector2Di(x_, ny); }

    inline Vector2Di add(const Vector2Di& b) const { return Vector2Di(x_ + b.x_, y_ + b.y_); }
    inline Vector2Di subtract(const Vector2Di& b) const { return Vector2Di(x_ - b.x_, y_ - b.y_); }
    inline Vector2Di multiply(long a) const { return Vector2Di(a * x_, a * y_); }

    inline BOOLEAN operator==(const Vector2Di& other) const { return x_ == other.x_ && y_ == other.y_; }
    inline BOOLEAN operator!=(const Vector2Di& other) const { return !(*this == other); }
    inline BOOLEAN equals(const Vector2Di& other) const { return (*this) == other; }
    inline long hashCode() const
    {
        unsigned long result = ((unsigned long)x_) & 0xFFFFFFFFUL;
        result = 31UL * result + (((unsigned long)y_) & 0xFFFFFFFFUL);
        return wrap32(result);
    }
    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
};

#endif
