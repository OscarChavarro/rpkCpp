#ifndef __VECTOR_2_DI__
#define __VECTOR_2_DI__

#include "java/lang/String.h"

/**
A point or a direction in the plane with integer coordinates.

The class does not know the unit of its coordinates: they can be the units
of a grid, the units of a map or fixed point numbers. The operations only
add, subtract and scale by an integer, in `int` arithmetic, so they give the
same result whatever the unit is.
*/
class Vector2Di {
    int x_;
    int y_;

public:
    inline Vector2Di() : x_(0), y_(0) {}
    inline Vector2Di(int x, int y) : x_(x), y_(y) {}

    inline int x() const { return x_; }
    inline int y() const { return y_; }
    inline Vector2Di withX(int nx) const { return Vector2Di(nx, y_); }
    inline Vector2Di withY(int ny) const { return Vector2Di(x_, ny); }

    inline Vector2Di add(const Vector2Di& b) const { return Vector2Di(x_ + b.x_, y_ + b.y_); }
    inline Vector2Di subtract(const Vector2Di& b) const { return Vector2Di(x_ - b.x_, y_ - b.y_); }
    inline Vector2Di multiply(int a) const { return Vector2Di(a * x_, a * y_); }

    inline bool operator==(const Vector2Di& other) const { return x_ == other.x_ && y_ == other.y_; }
    inline bool operator!=(const Vector2Di& other) const { return !(*this == other); }
    inline bool equals(const Vector2Di& other) const { return (*this) == other; }
    inline int hashCode() const
    {
        unsigned int result = static_cast<unsigned int>(x_);
        result = 31u * result + static_cast<unsigned int>(y_);
        return static_cast<int>(result);
    }
    java::String* toString() const;
};

#endif
