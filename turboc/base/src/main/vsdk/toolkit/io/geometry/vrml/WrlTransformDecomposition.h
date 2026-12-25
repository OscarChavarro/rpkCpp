#ifndef __WRL_TRANSFORM_DECOMPOSITION__
#define __WRL_TRANSFORM_DECOMPOSITION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
The fields of a VRML `Transform` (6.52) for an affine map, with `center`
at the origin: the map is T x R x SR x S x -SR.

The linear part L of a map with a positive determinant has a singular
value decomposition U x S x V^T with U and V rotations, so
L = (U x V^T) x V x S x V^T: R = U x V^T, SR = V and the scale is S. A map
with a reflection or a singular one cannot be written, because VRML
scales must be positive: `isWritable` tells.

Immutable.
*/
class WrlTransformDecomposition {
  private:
    enum { MAXIMUM_SWEEPS = 64 };
    static const double EQUAL_SCALE_TOLERANCE;

    BOOLEAN writable;
    Vector3Dd translation;
    Vector3Dd rotationAxis;
    double rotationAngle;
    Vector3Dd scale;
    Vector3Dd scaleOrientationAxis;
    double scaleOrientationAngle;

    /// BORROW: `matrixRef`, `valuesRef`, `vectorsRef`: valid during the call; never deleted here.
    static void symmetricEigen(double matrixRef[3][3], double valuesRef[3], double vectorsRef[3][3]);
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    static Matrix4x4d matrixOf(const double valuesRef[3][3]);

  public:
    explicit WrlTransformDecomposition(const Matrix4x4d &map);

    /// True when the linear part has a positive determinant
    BOOLEAN isWritable() const;
    const Vector3Dd &getTranslation() const;
    const Vector3Dd &getRotationAxis() const;
    double getRotationAngle() const;
    const Vector3Dd &getScale() const;
    const Vector3Dd &getScaleOrientationAxis() const;
    double getScaleOrientationAngle() const;

    /// The map the fields give back, as `WrlSceneImporter` composes a Transform
    Matrix4x4d compose() const;

    /**
    Axis and angle of a rotation matrix (its upper left 3 x 3 part).
    @param axisRef a unit axis; (0, 0, 1) for no rotation
    @param angleRef in [0, pi]
    */
    /// BORROW: `axisRef`, `angleRef`: valid during the call; never deleted here.
    static void axisAngleOf(const Matrix4x4d &rotation, Vector3Dd *axisRef, double *angleRef);
};

#endif
