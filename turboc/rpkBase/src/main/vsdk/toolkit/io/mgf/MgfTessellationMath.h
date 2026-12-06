#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __MGF_TESSELLATION_MATH__
#define __MGF_TESSELLATION_MATH__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class MgfTessellationMath {
  public:
    static const int MGF_PV_SIZE = 24;
    // Larger than any squared distance between two vertices of a face
    static const double HUGE_DISTANCE;

    static void formatFloat(char *target, int targetLength, double value);
    static void mgfMakeAxes(Vector3Dd *u, Vector3Dd *v, const Vector3Dd *w, double epsilon);
    static double normalizeAndGivePreviousNorm(Vector3Dd *vector, double epsilon);
    static bool isNull(const Vector3Dd &vector, double epsilon);
    static double distanceSquared(const Vector3Dd &a, const Vector3Dd &b);
    static bool doubleEqual(double a, double b, double tolerance);
    static void roundDeltaToZero(double &x, double epsilon);
};

/**
Tests whether two floating point numbers are equal within the given tolerance
*/
inline bool
MgfTessellationMath::doubleEqual(double a, double b, double tolerance) {
    return (a - b) > -tolerance && (a - b) < tolerance;
}

inline void
MgfTessellationMath::roundDeltaToZero(double &x, double epsilon) {
    if ( x <= epsilon && x >= -epsilon ) {
        x = 0;
    }
}

#endif
