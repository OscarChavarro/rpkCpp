package vsdk.toolkit.io.geometry.vrml;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Quaterniond;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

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
public class WrlTransformDecomposition {
    private static final int MAXIMUM_SWEEPS = 64;

    private static final double EQUAL_SCALE_TOLERANCE = 1e-12;

    private boolean writable;

    private Vector3Dd translation;

    private Vector3Dd rotationAxis;

    private double rotationAngle;

    private Vector3Dd scale;

    private Vector3Dd scaleOrientationAxis;

    private double scaleOrientationAngle;

    /**
    Cyclic Jacobi method (Golub and Van Loan, 8.5): the eigenvalues of a
    symmetric matrix, and its eigenvectors as the columns of a rotation
    */
    private static void symmetricEigen(double[][] matrix, double[] values, double[][] vectors)
    {
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                vectors[i][j] = i == j ? 1.0 : 0.0;
            }
        }
        for ( int sweep = 0; sweep < MAXIMUM_SWEEPS; sweep++ ) {
            double off = matrix[0][1] * matrix[0][1] + matrix[0][2] * matrix[0][2] + matrix[1][2] * matrix[1][2];
            if ( off == 0.0 ) {
                break;
            }
            for ( int p = 0; p < 2; p++ ) {
                for ( int q = p + 1; q < 3; q++ ) {
                    if ( matrix[p][q] == 0.0 ) {
                        continue;
                    }
                    double theta = (matrix[q][q] - matrix[p][p]) / (2.0 * matrix[p][q]);
                    double t = (theta >= 0.0 ? 1.0 : -1.0) / (Math.abs(theta) + Math.sqrt(theta * theta + 1.0));
                    double c = 1.0 / Math.sqrt(t * t + 1.0);
                    double s = t * c;
                    for ( int k = 0; k < 3; k++ ) {
                        double kp = matrix[k][p];
                        double kq = matrix[k][q];
                        matrix[k][p] = c * kp - s * kq;
                        matrix[k][q] = s * kp + c * kq;
                    }
                    for ( int k = 0; k < 3; k++ ) {
                        double pk = matrix[p][k];
                        double qk = matrix[q][k];
                        matrix[p][k] = c * pk - s * qk;
                        matrix[q][k] = s * pk + c * qk;
                    }
                    for ( int k = 0; k < 3; k++ ) {
                        double kp = vectors[k][p];
                        double kq = vectors[k][q];
                        vectors[k][p] = c * kp - s * kq;
                        vectors[k][q] = s * kp + c * kq;
                    }
                }
            }
        }
        for ( int i = 0; i < 3; i++ ) {
            values[i] = matrix[i][i];
        }
        double determinant =
            vectors[0][0] * (vectors[1][1] * vectors[2][2] - vectors[1][2] * vectors[2][1]) -
            vectors[0][1] * (vectors[1][0] * vectors[2][2] - vectors[1][2] * vectors[2][0]) +
            vectors[0][2] * (vectors[1][0] * vectors[2][1] - vectors[1][1] * vectors[2][0]);
        if ( determinant < 0.0 ) {
            for ( int k = 0; k < 3; k++ ) {
                vectors[k][2] = -vectors[k][2];
            }
        }
    }

    private static Matrix4x4d matrixOf(double[][] values)
    {
        double[][] full = new double[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                full[i][j] = i < 3 && j < 3 ? values[i][j] : (i == j ? 1.0 : 0.0);
            }
        }
        return new Matrix4x4d(full);
    }

    public WrlTransformDecomposition(Matrix4x4d map)
    {
        this.writable = false;
        this.translation = new Vector3Dd(map.get(0, 3), map.get(1, 3), map.get(2, 3));
        this.rotationAxis = new Vector3Dd(0, 0, 1);
        this.rotationAngle = 0.0;
        this.scale = new Vector3Dd(1, 1, 1);
        this.scaleOrientationAxis = new Vector3Dd(0, 0, 1);
        this.scaleOrientationAngle = 0.0;
        double[][] linear = new double[3][3];
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                linear[i][j] = map.get(i, j);
            }
        }
        double determinant =
            linear[0][0] * (linear[1][1] * linear[2][2] - linear[1][2] * linear[2][1]) -
            linear[0][1] * (linear[1][0] * linear[2][2] - linear[1][2] * linear[2][0]) +
            linear[0][2] * (linear[1][0] * linear[2][1] - linear[1][1] * linear[2][0]);
        if ( !(determinant > 0.0) || !Double.isFinite(determinant) ) {
            return;
        }

        // L^T x L = V x S^2 x V^T
        double[][] normal = new double[3][3];
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                normal[i][j] = linear[0][i] * linear[0][j] + linear[1][i] * linear[1][j] + linear[2][i] * linear[2][j];
            }
        }
        double[] squares = new double[3];
        double[][] v = new double[3][3];
        symmetricEigen(normal, squares, v);
        double[] s = new double[3];
        for ( int i = 0; i < 3; i++ ) {
            s[i] = Math.sqrt(squares[i] > 0.0 ? squares[i] : 0.0);
            if ( !(s[i] > 0.0) ) {
                return;
            }
        }
        double largest = Math.max(s[0], Math.max(s[1], s[2]));
        double smallest = Math.min(s[0], Math.min(s[1], s[2]));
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
        double[][] lv = new double[3][3];
        double[][] r = new double[3][3];
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                lv[i][j] = (linear[i][0] * v[0][j] + linear[i][1] * v[1][j] + linear[i][2] * v[2][j]) / s[j];
            }
        }
        for ( int i = 0; i < 3; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                r[i][j] = lv[i][0] * v[j][0] + lv[i][1] * v[j][1] + lv[i][2] * v[j][2];
            }
        }
        writable = true;
        scale = new Vector3Dd(s[0], s[1], s[2]);
        Vector3Dd[] axis = {null};
        double[] angle = {0};
        axisAngleOf(matrixOf(r), axis, angle);
        rotationAxis = axis[0];
        rotationAngle = angle[0];
        axisAngleOf(matrixOf(v), axis, angle);
        scaleOrientationAxis = axis[0];
        scaleOrientationAngle = angle[0];
    }

    /**
    True when the linear part has a positive determinant
    */
    public boolean isWritable()
    {
        return writable;
    }

    public Vector3Dd getTranslation()
    {
        return translation;
    }

    public Vector3Dd getRotationAxis()
    {
        return rotationAxis;
    }

    public double getRotationAngle()
    {
        return rotationAngle;
    }

    public Vector3Dd getScale()
    {
        return scale;
    }

    public Vector3Dd getScaleOrientationAxis()
    {
        return scaleOrientationAxis;
    }

    public double getScaleOrientationAngle()
    {
        return scaleOrientationAngle;
    }

    /**
    The map the fields give back, as `WrlSceneImporter` composes a Transform
    */
    public Matrix4x4d compose()
    {
        Matrix4x4d r = new Matrix4x4d().axisRotation(rotationAngle, rotationAxis);
        Matrix4x4d sr = new Matrix4x4d().axisRotation(scaleOrientationAngle, scaleOrientationAxis);
        return new Matrix4x4d().translation(translation)
            .multiply(r)
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(scale))
            .multiply(sr.transpose());
    }

    /**
    Axis and angle of a rotation matrix (its upper left 3 x 3 part).
    @param axis a unit axis; (0, 0, 1) for no rotation
    @param angle in [0, pi]
    */
    public static void axisAngleOf(Matrix4x4d rotation, Vector3Dd[] axis, double[] angle)
    {
        Quaterniond q = rotation.withoutTranslation().exportToQuaternion();
        Vector3Dd vector = q.direction();
        double scalar = q.magnitude();
        if ( scalar < 0.0 ) {
            vector = vector.multiply(-1.0);
            scalar = -scalar;
        }
        double sine = vector.length();
        if ( sine < VSDK.EPSILON ) {
            axis[0] = new Vector3Dd(0, 0, 1);
            angle[0] = 0.0;
        } else {
            axis[0] = vector.multiply(1.0 / sine);
            angle[0] = 2.0 * Math.atan2(sine, scalar);
        }
    }
}
