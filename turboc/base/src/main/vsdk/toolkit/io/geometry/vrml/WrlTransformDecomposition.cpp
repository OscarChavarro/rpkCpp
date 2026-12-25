#include <math.h>
#include "java/lang/Double.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/common/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.h"

const double WrlTransformDecomposition::EQUAL_SCALE_TOLERANCE = 1e-12;

WrlTransformDecomposition::WrlTransformDecomposition(const Matrix4x4d &map):
    writable(FALSE),
    translation(map.get(0, 3), map.get(1, 3), map.get(2, 3)),
    rotationAxis(0, 0, 1),
    rotationAngle(0.0),
    scale(1, 1, 1),
    scaleOrientationAxis(0, 0, 1),
    scaleOrientationAngle(0.0)
{
    double linear[3][3];
    int i;
    for ( i = 0; i < 3; i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            linear[i][j] = map.get(i, j);
        }
    }
    double determinant =
        linear[0][0] * (linear[1][1] * linear[2][2] - linear[1][2] * linear[2][1]) -
        linear[0][1] * (linear[1][0] * linear[2][2] - linear[1][2] * linear[2][0]) +
        linear[0][2] * (linear[1][0] * linear[2][1] - linear[1][1] * linear[2][0]);
    if ( !(determinant > 0.0) || !Double::isFinite(determinant) ) {
        return;
    }

    // L^T x L = V x S^2 x V^T
    double normal[3][3];
    for ( i = 0; i < 3; i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            normal[i][j] = linear[0][i] * linear[0][j] + linear[1][i] * linear[1][j] + linear[2][i] * linear[2][j];
        }
    }
    double squares[3];
    double v[3][3];
    symmetricEigen(normal, squares, v);
    double s[3];
    for ( i = 0; i < 3; i++ ) {
        s[i] = sqrt(squares[i] > 0.0 ? squares[i] : 0.0);
        if ( !(s[i] > 0.0) ) {
            return;
        }
    }
    double largest = Cpp98Support::fmax(s[0], Cpp98Support::fmax(s[1], s[2]));
    double smallest = Cpp98Support::fmin(s[0], Cpp98Support::fmin(s[1], s[2]));
    if ( largest - smallest <= EQUAL_SCALE_TOLERANCE * largest ) {
        // Any orientation fits a uniform scale: the identity is the simplest one
        double mean = (s[0] + s[1] + s[2]) / 3.0;
        for ( int i = 0; i < 3; i++ ) {
            s[i] = mean;
            for ( int j = 0; j < 3; j++ ) {
                v[i][j] = i == j ? 1.0 : 0.0;
            }
        }
    }

    // R = L x V x S^-1 x V^T
    double lv[3][3];
    double r[3][3];
    for ( i = 0; i < 3; i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            lv[i][j] = (linear[i][0] * v[0][j] + linear[i][1] * v[1][j] + linear[i][2] * v[2][j]) / s[j];
        }
    }
    for ( i = 0; i < 3; i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            r[i][j] = lv[i][0] * v[j][0] + lv[i][1] * v[j][1] + lv[i][2] * v[j][2];
        }
    }
    writable = TRUE;
    scale = Vector3Dd(s[0], s[1], s[2]);
    axisAngleOf(matrixOf(r), &rotationAxis, &rotationAngle);
    axisAngleOf(matrixOf(v), &scaleOrientationAxis, &scaleOrientationAngle);
}

/**
Cyclic Jacobi method (Golub and Van Loan, 8.5): the eigenvalues of a
symmetric matrix, and its eigenvectors as the columns of a rotation
*/
void
WrlTransformDecomposition::symmetricEigen(double matrixRef[3][3], double valuesRef[3], double vectorsRef[3][3])
{
    int i;
    for ( i = 0; i < 3; i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            vectorsRef[i][j] = i == j ? 1.0 : 0.0;
        }
    }
    for ( int sweep = 0; sweep < MAXIMUM_SWEEPS; sweep++ ) {
        double off = matrixRef[0][1] * matrixRef[0][1] + matrixRef[0][2] * matrixRef[0][2] + matrixRef[1][2] * matrixRef[1][2];
        if ( off == 0.0 ) {
            break;
        }
        for ( int p = 0; p < 2; p++ ) {
            for ( int q = p + 1; q < 3; q++ ) {
                if ( matrixRef[p][q] == 0.0 ) {
                    continue;
                }
                double theta = (matrixRef[q][q] - matrixRef[p][p]) / (2.0 * matrixRef[p][q]);
                double t = (theta >= 0.0 ? 1.0 : -1.0) / (fabs(theta) + sqrt(theta * theta + 1.0));
                double c = 1.0 / sqrt(t * t + 1.0);
                double s = t * c;
                int k;
                for ( k = 0; k < 3; k++ ) {
                    double kp = matrixRef[k][p];
                    double kq = matrixRef[k][q];
                    matrixRef[k][p] = c * kp - s * kq;
                    matrixRef[k][q] = s * kp + c * kq;
                }
                for ( k = 0; k < 3; k++ ) {
                    double pk = matrixRef[p][k];
                    double qk = matrixRef[q][k];
                    matrixRef[p][k] = c * pk - s * qk;
                    matrixRef[q][k] = s * pk + c * qk;
                }
                for ( k = 0; k < 3; k++ ) {
                    double kp = vectorsRef[k][p];
                    double kq = vectorsRef[k][q];
                    vectorsRef[k][p] = c * kp - s * kq;
                    vectorsRef[k][q] = s * kp + c * kq;
                }
            }
        }
    }
    for ( i = 0; i < 3; i++ ) {
        valuesRef[i] = matrixRef[i][i];
    }
    double determinant =
        vectorsRef[0][0] * (vectorsRef[1][1] * vectorsRef[2][2] - vectorsRef[1][2] * vectorsRef[2][1]) -
        vectorsRef[0][1] * (vectorsRef[1][0] * vectorsRef[2][2] - vectorsRef[1][2] * vectorsRef[2][0]) +
        vectorsRef[0][2] * (vectorsRef[1][0] * vectorsRef[2][1] - vectorsRef[1][1] * vectorsRef[2][0]);
    if ( determinant < 0.0 ) {
        for ( int k = 0; k < 3; k++ ) {
            vectorsRef[k][2] = -vectorsRef[k][2];
        }
    }
}

Matrix4x4d
WrlTransformDecomposition::matrixOf(const double valuesRef[3][3])
{
    double full[4][4];
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            full[i][j] = i < 3 && j < 3 ? valuesRef[i][j] : (i == j ? 1.0 : 0.0);
        }
    }
    return Matrix4x4d(full);
}

void
WrlTransformDecomposition::axisAngleOf(const Matrix4x4d &rotation, Vector3Dd *axisRef, double *angleRef)
{
    Quaterniond q = rotation.withoutTranslation().exportToQuaternion();
    Vector3Dd vector = q.direction();
    double scalar = q.magnitude();
    if ( scalar < 0.0 ) {
        vector = vector.multiply(-1.0);
        scalar = -scalar;
    }
    double sine = vector.length();
    if ( sine < VSDK::EPSILON ) {
        *axisRef = Vector3Dd(0, 0, 1);
        *angleRef = 0.0;
    } else {
        *axisRef = vector.multiply(1.0 / sine);
        *angleRef = 2.0 * atan2(sine, scalar);
    }
}

BOOLEAN
WrlTransformDecomposition::isWritable() const
{
    return writable;
}

const Vector3Dd &
WrlTransformDecomposition::getTranslation() const
{
    return translation;
}

const Vector3Dd &
WrlTransformDecomposition::getRotationAxis() const
{
    return rotationAxis;
}

double
WrlTransformDecomposition::getRotationAngle() const
{
    return rotationAngle;
}

const Vector3Dd &
WrlTransformDecomposition::getScale() const
{
    return scale;
}

const Vector3Dd &
WrlTransformDecomposition::getScaleOrientationAxis() const
{
    return scaleOrientationAxis;
}

double
WrlTransformDecomposition::getScaleOrientationAngle() const
{
    return scaleOrientationAngle;
}

Matrix4x4d
WrlTransformDecomposition::compose() const
{
    Matrix4x4d r = Matrix4x4d().axisRotation(rotationAngle, rotationAxis);
    Matrix4x4d sr = Matrix4x4d().axisRotation(scaleOrientationAngle, scaleOrientationAxis);
    return Matrix4x4d().translation(translation)
        .multiply(r)
        .multiply(sr)
        .multiply(Matrix4x4d().scale(scale))
        .multiply(sr.transpose());
}
