#ifndef __MGF_TESSELLATION_MATH__
#define __MGF_TESSELLATION_MATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class _MgfTessellationMath {
  public:
    enum { MGF_PV_SIZE = 24 };

    static void formatFloat(char *target, int targetLength, double value);
    static void mgfMakeAxes(Vector3Dd *u, Vector3Dd *v, const Vector3Dd *w, double epsilon);
    static double normalizeAndGivePreviousNorm(Vector3Dd *vector, double epsilon);
    static BOOLEAN isNull(const Vector3Dd &vector, double epsilon);
    static BOOLEAN doubleEqual(double a, double b, double tolerance);
    static void roundDeltaToZero(double &x, double epsilon);
};

/**
Tests whether two floating point numbers are equal within the given tolerance
*/
inline BOOLEAN
_MgfTessellationMath::doubleEqual(double a, double b, double tolerance) {
    return (a - b) > -tolerance && (a - b) < tolerance;
}

inline void
_MgfTessellationMath::roundDeltaToZero(double &x, double epsilon) {
    if ( x <= epsilon && x >= -epsilon ) {
        x = 0;
    }
}

#endif
