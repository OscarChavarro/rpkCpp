#ifndef __MGF_TESSELLATION_MATH__
#define __MGF_TESSELLATION_MATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class _MgfTessellationMath {
  public:
    enum { MGF_PV_SIZE = 24 };

    /// BORROW: `targetRef`: valid during the call; never deleted here.
    static void formatFloat(char *targetRef, int targetLength, double value);
    /// BORROW: `uRef`, `vRef`, `wRef`: valid during the call; never deleted here.
    static void mgfMakeAxes(Vector3Dd *uRef, Vector3Dd *vRef, const Vector3Dd *wRef, double epsilon);
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    static double normalizeAndGivePreviousNorm(Vector3Dd *vectorRef, double epsilon);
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
