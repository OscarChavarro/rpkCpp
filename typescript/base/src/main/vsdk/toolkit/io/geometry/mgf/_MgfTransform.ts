import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";

/**
A transform given by "xf" arguments: a matrix (row vectors are multiplied
on its left) and its scale factor, negative when it mirrors
*/
export class _MgfTransform {
    private transformMatrix: Matrix4x4d;
    private scaleFactor: number;

    // The identity, or a copy of another
    public constructor();
    public constructor(other: _MgfTransform);
    public constructor(other?: _MgfTransform) {
        if (other === undefined) {
            this.transformMatrix = Matrix4x4d.identityMatrix();
            this.scaleFactor = 1.0;
        } else {
            this.transformMatrix = other.transformMatrix;
            this.scaleFactor = other.scaleFactor;
        }
    }

    public getTransformMatrix(): Matrix4x4d {
        return this.transformMatrix;
    }

    public getScaleFactor(): number {
        return this.scaleFactor;
    }

    // Applies the given transform after this one
    public append(matrix: Matrix4x4d, scale: number): void {
        this.transformMatrix = this.transformMatrix.multiply(matrix);
        this.scaleFactor *= scale;
    }

    // Turns a mirroring transform into the same transform without the sign
    // of its scale; returns whether it mirrored
    public removeMirror(): boolean {
        if (this.scaleFactor < 0.0) {
            this.scaleFactor = -this.scaleFactor;
            return true;
        }
        return false;
    }
}
