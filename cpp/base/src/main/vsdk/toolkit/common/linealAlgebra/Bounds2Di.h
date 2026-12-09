#ifndef __BOUNDS_2_DI__
#define __BOUNDS_2_DI__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
An axis aligned rectangle of the plane with integer corners: the points
whose coordinates are between those of `minimum` and those of `maximum`,
both included.

As `Vector2Di`, the class does not know the unit of the coordinates. It does
not check that the minimum is below the maximum: a rectangle read from a file
is kept as it was written.
*/
class Bounds2Di {
    Vector2Di minimum;
    Vector2Di maximum;

public:
    inline Bounds2Di() : minimum(), maximum() {}
    inline Bounds2Di(const Vector2Di& minimumCorner, const Vector2Di& maximumCorner) : minimum(minimumCorner), maximum(maximumCorner) {}

    inline const Vector2Di& getMinimum() const { return minimum; }
    inline const Vector2Di& getMaximum() const { return maximum; }
    inline int getWidth() const { return maximum.x() - minimum.x(); }
    inline int getHeight() const { return maximum.y() - minimum.y(); }

    inline bool contains(const Vector2Di& point) const
    {
        return point.x() >= minimum.x() && point.x() <= maximum.x() && point.y() >= minimum.y() &&
               point.y() <= maximum.y();
    }

    inline bool operator==(const Bounds2Di& other) const
    {
        return minimum == other.minimum && maximum == other.maximum;
    }
    inline bool operator!=(const Bounds2Di& other) const { return !(*this == other); }
    inline bool equals(const Bounds2Di& other) const { return (*this) == other; }
    inline int hashCode() const { return 31 * minimum.hashCode() + maximum.hashCode(); }
    java::String* toString() const;
};

#endif
