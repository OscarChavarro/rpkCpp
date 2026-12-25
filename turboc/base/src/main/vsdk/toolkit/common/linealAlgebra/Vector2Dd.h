#ifndef __VECTOR_2_DD__
#define __VECTOR_2_DD__


#include <math.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
class Vector2Dd {
private:
    double x_;
    double y_;

private:
    static unsigned int hashDouble(double val) {
        unsigned char bytes[sizeof(double)];
        memcpy(bytes, &val, sizeof(double));
        unsigned int h = 0u;
        for (int i = 0; i < (int)sizeof(double); ++i)
            h = h * 31u + ((unsigned int)(bytes[i]));
        return h;
    }

public:
    Vector2Dd() : x_(0.0), y_(0.0) {}
    Vector2Dd(double x, double y) : x_(x), y_(y) {}

    static Vector2Dd copyOf(const Vector2Dd& other) { return Vector2Dd(other); }

    Vector2Dd multiply(double a) const { return Vector2Dd(a * x_, a * y_); }
    double length() const { return sqrt(x_ * x_ + y_ * y_); }
    Vector2Dd add(const Vector2Dd& b) const { return Vector2Dd(x_ + b.x_, y_ + b.y_); }
    Vector2Dd subtract(const Vector2Dd& b) const { return Vector2Dd(x_ - b.x_, y_ - b.y_); }

    /**
    Square of the length (the dot product with itself)
    */
    double lengthSquared() const { return x_ * x_ + y_ * y_; }

    Vector2Dd withX(double nx) const { return Vector2Dd(nx, y_); }
    Vector2Dd withY(double ny) const { return Vector2Dd(x_, ny); }

    BOOLEAN epsilonEquals(const Vector2Dd& other) const { return epsilonEquals(other, 1e-6); }
    BOOLEAN epsilonEquals(const Vector2Dd& other, double epsilon) const {
        if ( epsilon < 0.0 ) {
            Logger::reportMessage("Vector2Dd", Logger::ERROR, "epsilonEquals", "epsilon must be >= 0");
            throw VSDKFatalException("epsilon must be >= 0");
        }
        return Cpp98Support::abs(x_ - other.x_) <= epsilon && Cpp98Support::abs(y_ - other.y_) <= epsilon;
    }

    BOOLEAN operator==(const Vector2Dd& other) const { return x_ == other.x_ && y_ == other.y_; }
    BOOLEAN equals(const Vector2Dd& other) const { return (*this) == other; }
    int hashCode() const {
        unsigned int result = hashDouble(x_);
        result = 31u * result + hashDouble(y_);
        return (int)result;
    }
    /// OWN (return): new object; the caller deletes it.
    String* toString() const;

    double x() const { return x_; }
    void setX(double value) { x_ = value; }
    double y() const { return y_; }
    void setY(double value) { y_ = value; }
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const Vector2Dd &a, const Vector2Dd &b)
{
    return a == b;
}


#endif
