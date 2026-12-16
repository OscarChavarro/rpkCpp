#ifndef __MGF_TRANSFORM__
#define __MGF_TRANSFORM__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"

/**
A transform given by "xf" arguments: a matrix (row vectors are multiplied
on its left) and its scale factor, negative when it mirrors
*/
class _MgfTransform {
  private:
    Matrix4x4d transformMatrix;
    double scaleFactor;

  public:
    // The identity
    _MgfTransform();

    const Matrix4x4d &getTransformMatrix() const;
    double getScaleFactor() const;

    // Applies the given transform after this one
    void append(const Matrix4x4d &matrix, double scale);

    // Turns a mirroring transform into the same transform without the sign
    // of its scale; returns whether it mirrored
    BOOLEAN removeMirror();
};

#endif
