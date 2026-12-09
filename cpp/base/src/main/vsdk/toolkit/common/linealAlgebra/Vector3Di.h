#ifndef __VECTOR_3_DI__
#define __VECTOR_3_DI__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
A point or a direction in space with integer coordinates.

As `Vector2Di`, the class does not know the unit of its coordinates, and its
operations (add, subtract, scale by an integer) are done in `int` arithmetic.
*/
class Vector3Di {
    int x_;
    int y_;
    int z_;

public:
    inline Vector3Di() : x_(0), y_(0), z_(0) {}
    inline Vector3Di(int x, int y, int z) : x_(x), y_(y), z_(z) {}
    inline Vector3Di(const Vector2Di& xy, int z) : x_(xy.x()), y_(xy.y()), z_(z) {}

    inline int x() const { return x_; }
    inline int y() const { return y_; }
    inline int z() const { return z_; }
    /// The projection on the plane z = 0
    inline Vector2Di xy() const { return Vector2Di(x_, y_); }
    inline Vector3Di withX(int nx) const { return Vector3Di(nx, y_, z_); }
    inline Vector3Di withY(int ny) const { return Vector3Di(x_, ny, z_); }
    inline Vector3Di withZ(int nz) const { return Vector3Di(x_, y_, nz); }

    inline Vector3Di add(const Vector3Di& b) const { return Vector3Di(x_ + b.x_, y_ + b.y_, z_ + b.z_); }
    inline Vector3Di subtract(const Vector3Di& b) const { return Vector3Di(x_ - b.x_, y_ - b.y_, z_ - b.z_); }
    inline Vector3Di multiply(int a) const { return Vector3Di(a * x_, a * y_, a * z_); }

    inline bool operator==(const Vector3Di& other) const
    {
        return x_ == other.x_ && y_ == other.y_ && z_ == other.z_;
    }
    inline bool operator!=(const Vector3Di& other) const { return !(*this == other); }
    inline bool equals(const Vector3Di& other) const { return (*this) == other; }
    inline int hashCode() const
    {
        unsigned int result = static_cast<unsigned int>(x_);
        result = 31u * result + static_cast<unsigned int>(y_);
        result = 31u * result + static_cast<unsigned int>(z_);
        return static_cast<int>(result);
    }
    java::String* toString() const;
};

#endif
