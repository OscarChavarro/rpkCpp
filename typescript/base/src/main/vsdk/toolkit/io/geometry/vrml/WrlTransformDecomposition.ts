import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
import type { Quaterniond } from "../../../common/linealAlgebra/Quaterniond.js";
import { VSDK } from "../../../common/VSDK.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";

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
export class WrlTransformDecomposition {
    private static readonly MAXIMUM_SWEEPS: number = 64;

    private static readonly EQUAL_SCALE_TOLERANCE: number = 1e-12;

    private writable: boolean;

    private translation: Vector3Dd;

    private rotationAxis: Vector3Dd;

    private rotationAngle: number;

    private scale: Vector3Dd;

    private scaleOrientationAxis: Vector3Dd;

    private scaleOrientationAngle: number;

    /**
    Cyclic Jacobi method (Golub and Van Loan, 8.5): the eigenvalues of a
    symmetric matrix, and its eigenvectors as the columns of a rotation
    */
    private static symmetricEigen(matrix: Float64Array[], values: Float64Array, vectors: Float64Array[]): void {
        for (let i: number = 0; i < 3; i++) {
            for (let j: number = 0; j < 3; j++) {
                vectors[i]![j]! = i === j ? 1.0 : 0.0;
            }
        }
        for (let sweep: number = 0; sweep < WrlTransformDecomposition.MAXIMUM_SWEEPS; sweep++) {
            let off: number =
                matrix[0]![1]! * matrix[0]![1]! + matrix[0]![2]! * matrix[0]![2]! + matrix[1]![2]! * matrix[1]![2]!;
            if (off === 0.0) {
                break;
            }
            for (let p: number = 0; p < 2; p++) {
                for (let q: number = p + 1; q < 3; q++) {
                    if (matrix[p]![q]! === 0.0) {
                        continue;
                    }
                    let theta: number = (matrix[q]![q]! - matrix[p]![p]!) / (2.0 * matrix[p]![q]!);
                    let t: number =
                        (theta >= 0.0 ? 1.0 : -1.0) / (JavaMath.abs(theta) + JavaMath.sqrt(theta * theta + 1.0));
                    let c: number = 1.0 / JavaMath.sqrt(t * t + 1.0);
                    let s: number = t * c;
                    for (let k: number = 0; k < 3; k++) {
                        let kp: number = matrix[k]![p]!;
                        let kq: number = matrix[k]![q]!;
                        matrix[k]![p]! = c * kp - s * kq;
                        matrix[k]![q]! = s * kp + c * kq;
                    }
                    for (let k: number = 0; k < 3; k++) {
                        let pk: number = matrix[p]![k]!;
                        let qk: number = matrix[q]![k]!;
                        matrix[p]![k]! = c * pk - s * qk;
                        matrix[q]![k]! = s * pk + c * qk;
                    }
                    for (let k: number = 0; k < 3; k++) {
                        let kp: number = vectors[k]![p]!;
                        let kq: number = vectors[k]![q]!;
                        vectors[k]![p]! = c * kp - s * kq;
                        vectors[k]![q]! = s * kp + c * kq;
                    }
                }
            }
        }
        for (let i: number = 0; i < 3; i++) {
            values[i] = matrix[i]![i]!;
        }
        let determinant: number =
            vectors[0]![0]! * (vectors[1]![1]! * vectors[2]![2]! - vectors[1]![2]! * vectors[2]![1]!) -
            vectors[0]![1]! * (vectors[1]![0]! * vectors[2]![2]! - vectors[1]![2]! * vectors[2]![0]!) +
            vectors[0]![2]! * (vectors[1]![0]! * vectors[2]![1]! - vectors[1]![1]! * vectors[2]![0]!);
        if (determinant < 0.0) {
            for (let k: number = 0; k < 3; k++) {
                vectors[k]![2]! = -vectors[k]![2]!;
            }
        }
    }

    private static matrixOf(values: Float64Array[]): Matrix4x4d {
        let full: Float64Array[] = Array.from({ length: 4 }, () => new Float64Array(4));
        for (let i: number = 0; i < 4; i++) {
            for (let j: number = 0; j < 4; j++) {
                full[i]![j]! = i < 3 && j < 3 ? values[i]![j]! : i === j ? 1.0 : 0.0;
            }
        }
        return new Matrix4x4d(full.map((row) => Array.from(row)));
    }

    public constructor(map: Matrix4x4d) {
        this.writable = false;
        this.translation = new Vector3Dd(map.get(0, 3), map.get(1, 3), map.get(2, 3));
        this.rotationAxis = new Vector3Dd(0, 0, 1);
        this.rotationAngle = 0.0;
        this.scale = new Vector3Dd(1, 1, 1);
        this.scaleOrientationAxis = new Vector3Dd(0, 0, 1);
        this.scaleOrientationAngle = 0.0;
        let linear: Float64Array[] = Array.from({ length: 3 }, () => new Float64Array(3));
        for (let i: number = 0; i < 3; i++) {
            for (let j: number = 0; j < 3; j++) {
                linear[i]![j]! = map.get(i, j);
            }
        }
        let determinant: number =
            linear[0]![0]! * (linear[1]![1]! * linear[2]![2]! - linear[1]![2]! * linear[2]![1]!) -
            linear[0]![1]! * (linear[1]![0]! * linear[2]![2]! - linear[1]![2]! * linear[2]![0]!) +
            linear[0]![2]! * (linear[1]![0]! * linear[2]![1]! - linear[1]![1]! * linear[2]![0]!);
        if (!(determinant > 0.0) || !Double.isFinite(determinant)) {
            return;
        }

        // L^T x L = V x S^2 x V^T
        let normal: Float64Array[] = Array.from({ length: 3 }, () => new Float64Array(3));
        for (let i: number = 0; i < 3; i++) {
            for (let j: number = 0; j < 3; j++) {
                normal[i]![j]! =
                    linear[0]![i]! * linear[0]![j]! + linear[1]![i]! * linear[1]![j]! + linear[2]![i]! * linear[2]![j]!;
            }
        }
        let squares: Float64Array = new Float64Array(3);
        let v: Float64Array[] = Array.from({ length: 3 }, () => new Float64Array(3));
        WrlTransformDecomposition.symmetricEigen(normal, squares, v);
        let s: Float64Array = new Float64Array(3);
        for (let i: number = 0; i < 3; i++) {
            s[i] = JavaMath.sqrt(squares[i]! > 0.0 ? squares[i]! : 0.0);
            if (!(s[i]! > 0.0)) {
                return;
            }
        }
        let largest: number = JavaMath.max(s[0]!, JavaMath.max(s[1]!, s[2]!));
        let smallest: number = JavaMath.min(s[0]!, JavaMath.min(s[1]!, s[2]!));
        if (largest - smallest <= WrlTransformDecomposition.EQUAL_SCALE_TOLERANCE * largest) {
            // Any orientation fits a uniform scale: the identity is the simplest one
            let mean: number = (s[0]! + s[1]! + s[2]!) / 3.0;
            for (let i: number = 0; i < 3; i++) {
                s[i] = mean;
                for (let j: number = 0; j < 3; j++) {
                    v[i]![j]! = i === j ? 1.0 : 0.0;
                }
            }
        }

        // R = L x V x S^-1 x V^T
        let lv: Float64Array[] = Array.from({ length: 3 }, () => new Float64Array(3));
        let r: Float64Array[] = Array.from({ length: 3 }, () => new Float64Array(3));
        for (let i: number = 0; i < 3; i++) {
            for (let j: number = 0; j < 3; j++) {
                lv[i]![j]! =
                    (linear[i]![0]! * v[0]![j]! + linear[i]![1]! * v[1]![j]! + linear[i]![2]! * v[2]![j]!) / s[j]!;
            }
        }
        for (let i: number = 0; i < 3; i++) {
            for (let j: number = 0; j < 3; j++) {
                r[i]![j]! = lv[i]![0]! * v[j]![0]! + lv[i]![1]! * v[j]![1]! + lv[i]![2]! * v[j]![2]!;
            }
        }
        this.writable = true;
        this.scale = new Vector3Dd(s[0]!, s[1]!, s[2]!);
        let axis: Vector3Dd[] = [new Vector3Dd()];
        let angle: Float64Array = new Float64Array([0]);
        WrlTransformDecomposition.axisAngleOf(WrlTransformDecomposition.matrixOf(r), axis, angle);
        this.rotationAxis = axis[0]!;
        this.rotationAngle = angle[0]!;
        WrlTransformDecomposition.axisAngleOf(WrlTransformDecomposition.matrixOf(v), axis, angle);
        this.scaleOrientationAxis = axis[0]!;
        this.scaleOrientationAngle = angle[0]!;
    }

    /**
    True when the linear part has a positive determinant
    */
    public isWritable(): boolean {
        return this.writable;
    }

    public getTranslation(): Vector3Dd {
        return this.translation;
    }

    public getRotationAxis(): Vector3Dd {
        return this.rotationAxis;
    }

    public getRotationAngle(): number {
        return this.rotationAngle;
    }

    public getScale(): Vector3Dd {
        return this.scale;
    }

    public getScaleOrientationAxis(): Vector3Dd {
        return this.scaleOrientationAxis;
    }

    public getScaleOrientationAngle(): number {
        return this.scaleOrientationAngle;
    }

    /**
    The map the fields give back, as `WrlSceneImporter` composes a Transform
    */
    public compose(): Matrix4x4d {
        let r: Matrix4x4d = new Matrix4x4d().axisRotation(this.rotationAngle, this.rotationAxis);
        let sr: Matrix4x4d = new Matrix4x4d().axisRotation(this.scaleOrientationAngle, this.scaleOrientationAxis);
        return new Matrix4x4d()
            .translation(this.translation)
            .multiply(r)
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(this.scale))
            .multiply(sr.transpose());
    }

    /**
    Axis and angle of a rotation matrix (its upper left 3 x 3 part).
    @param axis a unit axis; (0, 0, 1) for no rotation
    @param angle in [0, pi]
    */
    public static axisAngleOf(rotation: Matrix4x4d, axis: Vector3Dd[], angle: Float64Array): void {
        let q: Quaterniond = rotation.withoutTranslation().exportToQuaternion();
        let vector: Vector3Dd = q.direction();
        let scalar: number = q.magnitude();
        if (scalar < 0.0) {
            vector = vector.multiply(-1.0);
            scalar = -scalar;
        }
        let sine: number = vector.length();
        if (sine < VSDK.EPSILON) {
            axis[0] = new Vector3Dd(0, 0, 1);
            angle[0] = 0.0;
        } else {
            axis[0] = vector.multiply(1.0 / sine);
            angle[0] = 2.0 * Math.atan2(sine, scalar);
        }
    }
}
