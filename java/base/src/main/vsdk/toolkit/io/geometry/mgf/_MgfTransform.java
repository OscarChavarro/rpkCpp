package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;

/**
A transform given by "xf" arguments: a matrix (row vectors are multiplied
on its left) and its scale factor, negative when it mirrors
*/
public class _MgfTransform {
    private Matrix4x4d transformMatrix;
    private double scaleFactor;

    // The identity
    public _MgfTransform()
    {
        transformMatrix = Matrix4x4d.identityMatrix();
        scaleFactor = 1.0;
    }

    public _MgfTransform(_MgfTransform other)
    {
        transformMatrix = other.transformMatrix;
        scaleFactor = other.scaleFactor;
    }

    public Matrix4x4d getTransformMatrix()
    {
        return transformMatrix;
    }

    public double getScaleFactor()
    {
        return scaleFactor;
    }

    // Applies the given transform after this one
    public void append(Matrix4x4d matrix, double scale)
    {
        transformMatrix = transformMatrix.multiply(matrix);
        scaleFactor *= scale;
    }

    // Turns a mirroring transform into the same transform without the sign
    // of its scale; returns whether it mirrored
    public boolean removeMirror()
    {
        if ( scaleFactor < 0.0 ) {
            scaleFactor = -scaleFactor;
            return true;
        }
        return false;
    }
}
