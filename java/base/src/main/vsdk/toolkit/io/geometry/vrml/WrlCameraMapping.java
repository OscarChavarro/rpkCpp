package vsdk.toolkit.io.geometry.vrml;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

/**
Conversion between a VRML `Viewpoint` (6.53) and a VITRAL `Camera`. It
depends on `Camera` only, not on the VRML document classes, so that
applications that write viewpoints by themselves can use it.

A Viewpoint looks along -Z with +Y up, rotated by its `orientation` (axis
and angle) and placed at its `position`, in the coordinates of its parent
nodes. Its `fieldOfView` (radians) is the angle of the smaller side of the
view, while the `fov` of a `Camera` (degrees) is always the vertical one:
both meet through the aspect of the camera's viewport.
*/
public class WrlCameraMapping {
    private static final double DEFAULT_FIELD_OF_VIEW = 0.785398;

    /**
    Aims the camera as the Viewpoint: its position, orientation and field
    of view. Projection mode, near and far distances and viewport stay.
    @param placement from the coordinates of the Viewpoint to the ones of
    the camera; it may scale and shear, but must not be singular
    */
    public static void applyViewpoint(Vector3Dd position, Vector3Dd axis, double angle, double fieldOfView, Matrix4x4d placement, Camera camera)
    {
        Matrix4x4d rotation = new Matrix4x4d().axisRotation(angle, axis);
        Vector3Dd front = direction(placement, direction(rotation, new Vector3Dd(0, 0, -1))).normalized();
        Vector3Dd up = orthogonalTo(
            direction(placement, direction(rotation, new Vector3Dd(0, 1, 0))), front);
        Vector3Dd where = placement.multiply(position);

        camera.setPosition(where);
        camera.setFocusedPositionDirect(where.add(front));
        camera.setUpDirect(up);
        camera.setLeftDirect(up.crossProduct(front));
        camera.setFov(verticalDegrees(fieldOfView, aspectOf(camera)));
        camera.updateVectors();
    }

    /**
    The Viewpoint that shows what the camera shows.
    @param toViewpoint from the coordinates of the camera to the ones the
    Viewpoint is written in
    @param axis a unit axis; (0, 0, 1) for no rotation
    @param angle in [0, pi]
    */
    public static void computeViewpoint(Camera camera, Matrix4x4d toViewpoint,
        Vector3Dd[] position, Vector3Dd[] axis, double[] angle, double[] fieldOfView)
    {
        Vector3Dd front = direction(toViewpoint, camera.getFront()).normalized();
        Vector3Dd up = orthogonalTo(direction(toViewpoint, camera.getUp()), front);
        Vector3Dd right = front.crossProduct(up);

        // The rotation that takes +X, +Y and -Z of the Viewpoint to right, up and front
        Matrix4x4d rotation = new Matrix4x4d()
            .withVal(0, 0, right.x()).withVal(0, 1, up.x()).withVal(0, 2, -front.x())
            .withVal(1, 0, right.y()).withVal(1, 1, up.y()).withVal(1, 2, -front.y())
            .withVal(2, 0, right.z()).withVal(2, 1, up.z()).withVal(2, 2, -front.z());
        WrlTransformDecomposition.axisAngleOf(rotation, axis, angle);
        position[0] = toViewpoint.multiply(camera.getPosition());
        fieldOfView[0] = fieldOfViewOf(camera.getFov(), aspectOf(camera));
    }

    /**
    Vertical field of view in degrees, of a VRML fieldOfView seen through a viewport of that aspect (width / height)
    */
    public static double verticalDegrees(double fieldOfView, double aspect)
    {
        double vertical = fieldOfView;
        if ( aspect < 1.0 ) {
            // The width is the smaller side
            vertical = 2.0 * Math.atan(Math.tan(fieldOfView / 2.0) / aspect);
        }
        return vertical * 180.0 / Math.PI;
    }

    /**
    The VRML fieldOfView of a vertical field of view in degrees and a viewport aspect
    */
    public static double fieldOfViewOf(double verticalDegrees, double aspect)
    {
        double vertical = verticalDegrees * Math.PI / 180.0;
        if ( aspect < 1.0 ) {
            return 2.0 * Math.atan(Math.tan(vertical / 2.0) * aspect);
        }
        return vertical;
    }

    /**
    45 degrees, the default of Viewpoint
    */
    public static double getDefaultFieldOfView()
    {
        return DEFAULT_FIELD_OF_VIEW;
    }

    private static double aspectOf(Camera camera)
    {
        double width = camera.getViewportXSize();
        double height = camera.getViewportYSize();
        return (width < 1.0 ? 1.0 : width) / (height < 1.0 ? 1.0 : height);
    }

    /**
    A direction through the linear part of an affine map (column vectors, as `multiply`)
    */
    private static Vector3Dd direction(Matrix4x4d map, Vector3Dd v)
    {
        return map.withoutTranslation().multiply(v);
    }

    /**
    a without its component along the unit vector b, normalized
    */
    private static Vector3Dd orthogonalTo(Vector3Dd a, Vector3Dd b)
    {
        return a.subtract(b.multiply(a.dotProduct(b))).normalized();
    }
}
