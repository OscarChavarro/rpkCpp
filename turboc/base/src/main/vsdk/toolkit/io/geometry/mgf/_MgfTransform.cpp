#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransform.h"

_MgfTransform::_MgfTransform():
    transformMatrix(Matrix4x4d::identityMatrix()),
    scaleFactor(1.0)
{
}

const Matrix4x4d &
_MgfTransform::getTransformMatrix() const {
    return transformMatrix;
}

double
_MgfTransform::getScaleFactor() const {
    return scaleFactor;
}

void
_MgfTransform::append(const Matrix4x4d &matrix, double scale) {
    transformMatrix = transformMatrix.multiply(matrix);
    scaleFactor *= scale;
}

BOOLEAN
_MgfTransform::removeMirror() {
    if ( scaleFactor < 0.0 ) {
        scaleFactor = -scaleFactor;
        return TRUE;
    }
    return FALSE;
}
