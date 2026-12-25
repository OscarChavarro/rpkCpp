#ifndef __BOUNDS_2_DI__
#define __BOUNDS_2_DI__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
An axis aligned rectangle of the plane with integer corners: the points
whose coordinates are between those of `minimum` and those of `maximum`,
both included.

As `Vector2Di`, the class does not know the unit of the coordinates. It does
not check that the minimum is below the maximum: a rectangle read from a file
is kept as it was written.

C++ port note: long coordinates, as `Vector2Di`; hashCode wraps in 32 bits
as the cpp port does.
*/
class Bounds2Di {
    Vector2Di minimum;
    Vector2Di maximum;

public:
    inline Bounds2Di() : minimum(), maximum() {}
    inline Bounds2Di(const Vector2Di& minimumCorner, const Vector2Di& maximumCorner) : minimum(minimumCorner), maximum(maximumCorner) {}

    inline const Vector2Di& getMinimum() const { return minimum; }
    inline const Vector2Di& getMaximum() const { return maximum; }
    inline long getWidth() const { return maximum.x() - minimum.x(); }
    inline long getHeight() const { return maximum.y() - minimum.y(); }

    inline BOOLEAN contains(const Vector2Di& point) const
    {
        return point.x() >= minimum.x() && point.x() <= maximum.x() && point.y() >= minimum.y() &&
               point.y() <= maximum.y();
    }

    inline BOOLEAN operator==(const Bounds2Di& other) const
    {
        return minimum == other.minimum && maximum == other.maximum;
    }
    inline BOOLEAN operator!=(const Bounds2Di& other) const { return !(*this == other); }
    inline BOOLEAN equals(const Bounds2Di& other) const { return (*this) == other; }
    long hashCode() const;
    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
};

#endif
