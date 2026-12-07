//=   decouple JOGL from the Camera data model, extra utilitary methods     =
//=   added                                                                 =
//=   of coordinate base system and access maintaining ortoghonality.       =
//=   consistent with JOGL/OpenGL transformation interpretation.            =
//=   clipping functionality                                                =

package vsdk.toolkit.environment.camera;
import java.io.Serial;
import java.util.concurrent.atomic.AtomicLong;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.Entity;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

public class Camera extends Entity
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20060502L;

    // Global constants
    public static final int OPCODE_FAR = (0x01 << 1);
    public static final int OPCODE_NEAR = (0x01 << 2);
    public static final int OPCODE_RIGHT = (0x01 << 3);
    public static final int OPCODE_LEFT = (0x01 << 4);
    public static final int OPCODE_UP = (0x01 << 5);
    public static final int OPCODE_DOWN = (0x01 << 6);

    public static final int PROJECTION_MODE_ORTHOGONAL = 4;
    public static final int PROJECTION_MODE_PERSPECTIVE = 5;

    // Basic Camera Model
    private Vector3Dd up;
    private Vector3Dd front;
    private Vector3Dd left;
    private Vector3Dd position;
    private double focalDistance;
    private int projectionMode;
    
    /// This is vertical field of vision
    private double fov;
    private double orthogonalZoom;
    private double nearPlaneDistance;
    private double farPlaneDistance;

    /// This string should be used for specific application defined
    /// functionality. Can be null.
    private String name;

    /**
    Una `Camera` debe saber de qu&eacute; tama&ntilde;o es el viewport para
    el cual est&aacute; generando una proyecci&oacute;n, para poder modificar
    sus par&aacute;metros internos en funci&oacute;n del &aacute;ngulo de
    vision (`fov`) y de la actual proporci&oacute;n de ancho/alto del
    viewport. Las variables internas `viewportXSize` y `viewportYSize`
    representan el tama&nacute;o en pixels para el viewport, y son valores
    que solo pueden ser cambiados por el m&eacute;todo 
    `Camera::updateViewportResize`. Estos dos valores son para uso interno de
    la clase c&aacute;mara y no pueden ser consultados (i.e. son una copia
    de la configuraci&oacute;n del viewport, que debe ser administrado por
    la aplicaci&oacute;n que use `Camera`s).
    */
    private double viewportXSize;
    /// Check `viewportXSize`'s documentation
    private double viewportYSize;

    // Private values which are preprocessed to speed up calculations
    private Vector3Dd frontWithScale, upWithScale, rightWithScale;

    /**
    cpp `Camera.cpp` static helper: `degrees * PI / 180.0`. It is not
    `Math.toRadians` (`degrees * 0.017453292519943295`), which rounds some
    angles one ulp differently and shifts the primary rays.
    */
    private static double degreesToRadians(double degrees)
    {
        return degrees * Math.PI / 180.0;
    }
    private Matrix4x4d normalizingTransformation;
    private final AtomicLong modificationVersion = new AtomicLong();
    
    public Camera() 
    {
        position = new Vector3Dd(0,-5,1);
        
        up = new Vector3Dd(0,0,1);
        front=new Vector3Dd(0,1,0);
        left=new Vector3Dd(-1,0,0);
        
        fov = 60;
        viewportXSize = 320;
        viewportYSize = 320;

        projectionMode = PROJECTION_MODE_PERSPECTIVE;
        orthogonalZoom = 1;
        nearPlaneDistance = 0.05;
        farPlaneDistance = 100;

        focalDistance = 10;
        updateVectors();
    }

    public Camera(Camera b)
    {
        position = new Vector3Dd(b.position);
        
        up = new Vector3Dd(b.up);
        front=new Vector3Dd(b.front);
        left=new Vector3Dd(b.left);
        
        fov = b.fov;
        viewportXSize = b.viewportXSize;
        viewportYSize = b.viewportYSize;

        projectionMode = b.projectionMode;
        orthogonalZoom = b.orthogonalZoom;
        nearPlaneDistance = b.nearPlaneDistance;
        farPlaneDistance = b.farPlaneDistance;

        focalDistance = b.focalDistance;
        name = b.name;

        updateVectors();
    }

    public Matrix4x4d getNormalizingTransformation()
    {
        return normalizingTransformation;
    }

    public long getModificationVersion()
    {
        return modificationVersion.get();
    }

    private void markModified()
    {
        modificationVersion.incrementAndGet();
    }

    public String getName()
    {
        return name;
    }

    public void setName(String n)
    {
        name = n;
        markModified();
    }

    public double getViewportXSize()
    {
        return viewportXSize;
    }

    public double getViewportYSize()
    {
        return viewportYSize;
    }

    public Vector3Dd getPosition()
    {
        return position;
    }

    public void setPosition(Vector3Dd position)
    {
        this.position = new Vector3Dd(position);
        markModified();
    }
    
    public Vector3Dd getFocusedPosition()
    {
        Vector3Dd partial;
        Vector3Dd result;
        partial = front.multiply(focalDistance);
        result = position.add(partial);
        return result;
    }

    /**
    This method changes the `front` unit vector and the `focalDistance` based 
    on `focusedPosition` parameter and current `eyePosition` value, WITHOUT
    changing any other vector. This method does NOT change the value of `up`
    of `left` vectors and can be used in advanced applications to directly
    access basic camera parameters.
    @param focusedPosition
    */
    public void setFocusedPositionDirect(Vector3Dd focusedPosition)
    {
        Vector3Dd partial;

        partial = focusedPosition.subtract(position);
        front = new Vector3Dd(partial);
        focalDistance = front.length();
        front = front.normalized();
        markModified();
    }

    /**
    This method changes the `front` unit vector, the `focalDistance`, the 
    `left` vector and the `up` vector, based on:
      - `focusedPosition` parameter
      - current `eyePosition` value
      - current `up` vector (taken as a hint)
    This method CAN change the value of `up` and `left` vectors, to
    allow the user specify a left-handed orthogonal reference frame formed by
    the vectors [up, front, left]. The initial up vector is taken as a hint
    to specify a new up vector, similar to the original but forming a 90
    degree angle with the front direction. The left vector is always changed
    to form a third orthogonal vectors to former ones. Note that the three
    resulting vectors are left normalized.
    If `up` is parallel to the new `front` direction, the former `left` is used as
    the hint.
    @param focusedPosition
    */
    public void setFocusedPositionMaintainingOrthogonality(Vector3Dd focusedPosition)
    {
        front = focusedPosition.subtract(position);
        focalDistance = front.length();
        front = front.normalized();

        left = orthogonalLeft(up);

        up = front.crossProduct(left);
        up = up.normalized();
        markModified();
    }

    public Vector3Dd getUp()
    {
        return up;
    }

    public Vector3Dd getFrontWithScale()
    {
        return frontWithScale;
    }

    public Vector3Dd getUpWithScale()
    {
        return upWithScale;
    }

    public Vector3Dd getRightWithScale()
    {
        return rightWithScale;
    }

    public Vector3Dd getFront()
    {
        return front;
    }

    public Vector3Dd getLeft()
    {
        return left;
    }

    /**
    This method overwrites current `up` vector value, without considering the
    ill-case of getting `up` and `front` vectors pointing in the same
    direction.

    For non-advanced programmers, it is desireable to invoke the 
    `setUpMaintainingOrthogonality` method instead of this one.
    @param up
    */
    public void setUpDirect(Vector3Dd up)
    {
        this.up = new Vector3Dd(up);
        markModified();
    }

    /**
    This method overwrites current `left` vector value, without considering the
    ill-case of getting `left` and `front` (or `up` vectors pointing in the
    same direction.

    For non-advanced programmers, it is desireable to invoke the 
    `setLeftMaintainingOrthogonality` method instead of this one.
    @param left
    */
    public void setLeftDirect(Vector3Dd left)
    {
        this.left = new Vector3Dd(left);
        markModified();
    }

    /**
    En este metodo no se tiene en cuenta si up y front quedan mirando 
    para el mismo lado.
    @param up
     */
    public void setUpMaintainingOrthogonality(Vector3Dd up)
    {
        up = up.normalized();

        left = orthogonalLeft(up);
 
        this.up = front.crossProduct(left).normalized();
        markModified();
    }

    public double getFov()
    {
        return fov;
    }

    public void setFov(double fov)
    {
        this.fov = fov;
        markModified();
    }

    public double getNearPlaneDistance()
    {
        return nearPlaneDistance;
    }

    public void setNearPlaneDistance(double nearPlaneDistance)
    {
        this.nearPlaneDistance = nearPlaneDistance;
        markModified();
    }

    public double getFarPlaneDistance()
    {
        return farPlaneDistance;
    }

    public void setFarPlaneDistance(double farPlaneDistance)
    {
        this.farPlaneDistance = farPlaneDistance;
        markModified();
    }

    public int getProjectionMode()
    {
        return projectionMode;
    }

    public void setProjectionMode(int projectionMode)
    {
        this.projectionMode = projectionMode;
        markModified();
    }

    public void updateViewportResize(int dx, int dy)
    {
        viewportXSize = dx;
        viewportYSize = dy;
        updateVectors();
        markModified();
    }

    /**
    @param referenceUp
    @return the unit vector orthogonal to `referenceUp` and `front`. If they are
    parallel, current `left` is kept, made orthogonal to `front`.
    */
    private Vector3Dd orthogonalLeft(Vector3Dd referenceUp)
    {
        Vector3Dd candidate = referenceUp.crossProduct(front);
        if ( candidate.length() < VSDK.EPSILON ) {
            candidate = left.subtract(front.multiply(left.dotProduct(front)));
        }
        if ( candidate.length() < VSDK.EPSILON ) {
            Vector3Dd axis = Math.abs(front.x()) < 0.5 ? new Vector3Dd(1, 0, 0) : new Vector3Dd(0, 1, 0);
            candidate = axis.crossProduct(front);
        }
        return candidate.normalized();
    }

    /**
    PRE:
      - focusedPosition y eyePosition tienen que ser diferentes!
    POST:
      - left queda normalizado
      - up queda normalizado
    \todo  Document the way in which vectors are calculated, acording to
    the projection transformation.
    */
    public final void updateVectors()
    {
        up = up.normalized();
        left = left.normalized();
        front = front.normalized();
        if ( Math.abs(up.crossProduct(front).dotProduct(left)) < VSDK.EPSILON ) {
            // The vectors are not a base: two of them are parallel
            left = orthogonalLeft(up);
            up = front.crossProduct(left).normalized();
        }

        // An empty viewport (i.e. a minimized window) is taken as one pixel
        double fovFactor = Math.max(1.0, viewportXSize) / Math.max(1.0, viewportYSize);
        frontWithScale = front.multiply(0.5);
        upWithScale = up.multiply(Math.tan(degreesToRadians(fov/2)));
        rightWithScale = left.multiply(-fovFactor*Math.tan(degreesToRadians(fov/2)));

        //-----------------------------------------------------------------
        /*
        The normalizing transformation of current camera is such that transforms
        points in space to make it lie in the canonical view volume space,
        and it is calculated following the mechanism described on sections
        [FOLE1992].6.5.1 and [FOLE1992].6.5.2.
        */
        normalizingTransformation = new Matrix4x4d();
        // 1. Translate the "VRP" point to the origin
        Vector3Dd VRP;
        Matrix4x4d T1 = new Matrix4x4d();

        // Warning: near plane clipping
        VRP = position.add(front.multiply(nearPlaneDistance));
        T1 = T1.translation(VRP.multiply(-1));

        // 2. Rotate the "VRC" coordinate system such as the front axis
        //    become the -z axis
        Matrix4x4d R1;
        R1 = getRotation();
        R1 = R1.invert();
        
        Matrix4x4d R2 = new Matrix4x4d();
        R2 = R2.eulerAnglesRotation(degreesToRadians(90), degreesToRadians(-90), 0);
        Matrix4x4d RTOTAL = R2.multiply(R1);

        //System.out.println("----------------------");
        //System.out.println("R1: " + R1);
        //Vector3Dd myVPN = front.multiply(-1);
        //System.out.println("MyVPN: " + myVPN);
        //Vector3Dd normalizedVPN = RTOTAL.multiply(myVPN);
        //System.out.println("NormalizedVPN: " + normalizedVPN);
        
        // 3. Translate such that the center of projection is at the origin
        Matrix4x4d T2 = new Matrix4x4d();
        T2 = T2.translation(0, 0, -nearPlaneDistance);

        // 4. Shear such that the center line of the view volume becomes the
        //    z axis


        // 5. Scale such that the view volume becomes the canonical perspective
        //    view volume
        Matrix4x4d S1 = new Matrix4x4d();
        Matrix4x4d S2 = new Matrix4x4d();
        double ddx, ddy;

        // 5.1. Non proportional scaling to adjust the slopes of the piramid
        // planes to fix 45 degrees in u and v directions
        ddx = rightWithScale.length();
        ddy = upWithScale.length();
        S1 = S1.scale(ddx, ddy, 1);
        S1 = S1.invert();
        
        // 5.2. Proportional scaling such that the near clipping plane is at
        // distance 1 from the center of projection, maintaining the piramid
        // form
        double ddz = nearPlaneDistance > 0.0 ? 1.0/nearPlaneDistance : 1.0;
        S2 = S2.scale(ddz, ddz, ddz);

        // 6. Translate the center of projection to <0, 0, 1>, where
        // `Matrix4x4d.canonicalPerspectiveProjection` expects it, and the near
        // clipping plane to z = 0
        Matrix4x4d T3 = new Matrix4x4d();
        T3 = T3.translation(0, 0, 1);

        normalizingTransformation = 
            T3.multiply(S2.multiply(S1.multiply(T2.multiply(RTOTAL.multiply(T1)))));
        
        //System.out.println("normalizingTransformation: " + normalizingTransformation);
    }

    public CameraSnapshot exportToCameraSnapshot()
    {
        return exportToCameraSnapshot((int)viewportXSize, (int)viewportYSize);
    }

    /**
    As cpp `Camera::exportToCameraSnapshot` (a const method): the snapshot is
    taken from a copy resized to the given viewport, and this camera is left
    unchanged in its vectors. The copy constructor and the resize both call
    `updateVectors`, so the snapshot vectors are normalized as many times as
    in cpp, which matters in the last bit of nearly unit vectors.
    Java only: this camera keeps the historic side effect of taking the
    viewport size (without renormalizing its vectors), which callers such as
    `calculateProjectionMatrix` users rely on.
    */
    public CameraSnapshot exportToCameraSnapshot(int viewportXSize, int viewportYSize)
    {
        Camera tmp = new Camera(this);
        if ( this.viewportXSize != viewportXSize || this.viewportYSize != viewportYSize ) {
            this.viewportXSize = viewportXSize;
            this.viewportYSize = viewportYSize;
            markModified();
        }
        tmp.viewportXSize = viewportXSize;
        tmp.viewportYSize = viewportYSize;
        tmp.updateVectors();
        return new CameraSnapshot(
            tmp.position,
            tmp.front,
            tmp.left,
            tmp.up,
            tmp.projectionMode,
            tmp.orthogonalZoom,
            tmp.viewportXSize,
            tmp.viewportYSize,
            tmp.frontWithScale,
            tmp.upWithScale,
            tmp.rightWithScale,
            tmp.nearPlaneDistance,
            tmp.farPlaneDistance);
    }

    public double getOrthogonalZoom()
    {
        return orthogonalZoom;
    }

    public void setOrthogonalZoom(double orthogonalZoom)
    {
        this.orthogonalZoom = orthogonalZoom;
        markModified();
    }

    public void setRotation(Matrix4x4d R)
    {
        up = up.withX(R.get(0, 2));
        up = up.withY(R.get(1, 2));
        up = up.withZ(R.get(2, 2));
        up = up.normalized();

        front = front.withX(R.get(0, 0));
        front = front.withY(R.get(1, 0));
        front = front.withZ(R.get(2, 0));
        front = front.normalized();

        left = left.withX(R.get(0, 1));
        left = left.withY(R.get(1, 1));
        left = left.withZ(R.get(2, 1));
        left = left.normalized();
        markModified();
    }

    public Matrix4x4d getRotation()
    {
        //------------------------------------------------------------
        Matrix4x4d R = new Matrix4x4d()
            .withVal(0, 0, front.x()).withVal(0, 1, left.x()).withVal(0, 2, up.x())
            .withVal(1, 0, front.y()).withVal(1, 1, left.y()).withVal(1, 2, up.y())
            .withVal(2, 0, front.z()).withVal(2, 1, left.z()).withVal(2, 2, up.z());

        return R;
    }
    
    /**
    Note that projectionMatrix = transformationMatrix*viewVolumeMatrix
    @return projection matrix representing view volume component
    */
    public Matrix4x4d calculateViewVolumeMatrix()
    {
        //- Calculate the base projection matrix ----------------------------
        double leftDistance, rightDistance, upDistance, downDistance, aspect;
        Matrix4x4d P = new Matrix4x4d();

        aspect = viewportXSize / viewportYSize; 
        switch ( projectionMode ) {
          case Camera.PROJECTION_MODE_ORTHOGONAL:
            P = P.orthogonalProjection(-aspect/orthogonalZoom,
                                       aspect/orthogonalZoom,
                                       -1/orthogonalZoom, 1/orthogonalZoom,
                                       nearPlaneDistance, farPlaneDistance);
            break;
          case Camera.PROJECTION_MODE_PERSPECTIVE:
            upDistance = nearPlaneDistance * Math.tan(degreesToRadians(fov/2));
            downDistance = -upDistance;
            leftDistance = aspect * downDistance;
            rightDistance = aspect * upDistance;
            P = P.frustumProjection(leftDistance, rightDistance,
                                    downDistance, upDistance,
                                    nearPlaneDistance, farPlaneDistance);
            break;
        }
        return P;
    }

    /**
    Note that projectionMatrix = transformationMatrix*viewVolumeMatrix.
    @return transformation component for projection matrix for current camera
    */
    public Matrix4x4d calculateTransformationMatrix()
    {
        //- Take into account the camera position and orientation ----------
        Matrix4x4d R;
        Matrix4x4d R1;
        Matrix4x4d T1 = new Matrix4x4d();
        Matrix4x4d R_adic2 = new Matrix4x4d();
        Matrix4x4d R_adic1 = new Matrix4x4d();
        Matrix4x4d R2 = new Matrix4x4d();

        R1 = getRotation();
        R1 = R1.invert();

        T1 = T1.translation(-position.x(), -position.y(), -position.z());
        R_adic2 = R_adic2.axisRotation(degreesToRadians(90), 0, 0, 1);
        R_adic1 = R_adic1.axisRotation(degreesToRadians(-90), 1, 0, 0);

        R = R_adic1.multiply(R_adic2.multiply(R1.multiply(T1)));

        return R;
    }

    /**
    Note that projectionMatrix = transformationMatrix*viewVolumeMatrix
    @return projection matrix for current camera, including transformation
    and view volume components
    */
    public Matrix4x4d calculateProjectionMatrix()
    {
        Matrix4x4d P = calculateViewVolumeMatrix();
        Matrix4x4d R = calculateTransformationMatrix();
        return P.multiply(R);
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return human readable representation of current camera's information
    */
    @Override
    public String toString()
    {
        //------------------------------------------------------------
        String msg;

        msg = "<Camera>:\n";
        msg += "  - Name: \"" + getName() + "\"\n";
        if ( projectionMode == PROJECTION_MODE_PERSPECTIVE ) {
            msg = msg + "  - Camera in PERSPECTIVE projection mode\n";
          }
          else if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            msg = msg + "  - Camera in PARALEL projection mode\n";
            msg = msg + "  - Orthogonal zoom = " + orthogonalZoom + "\n";
          }
          else {
            msg = msg + "  - UNKNOWN Camera projection mode!\n";
        }

        msg = msg + "  - eyePosition(x, y, z) = " + position + "\n";
        msg = msg + "  - focusedPointPosition(x, y, z) = " + position.add(front.multiply(focalDistance)) + "\n";

        //------------------------------------------------------------
        Matrix4x4d R, TP;
        double yaw, pitch, roll;

        TP = calculateProjectionMatrix();
        R = getRotation();
        yaw = R.obtainEulerYawAngle();
        pitch = R.obtainEulerPitchAngle();
        roll = R.obtainEulerRollAngle();

        msg = msg + "  - Rotation yaw/pitch/roll: <" +
            VSDK.formatDouble(yaw) + ", " +
            VSDK.formatDouble(pitch) + ", " +
            VSDK.formatDouble(roll) + "> RAD (<" +
            VSDK.formatDouble(Math.toDegrees(yaw)) + ", " +
            VSDK.formatDouble(Math.toDegrees(pitch)) + ", " +
            VSDK.formatDouble(Math.toDegrees(roll)) + "> DEG)\n";

        msg = msg + "  - Rotation quaternion: " + R.exportToQuaternion() + "\n";

        //------------------------------------------------------------
        updateVectors();
        msg = msg + "  - Reference frame:\n";
        msg = msg + "    . Vector UP = " + up + " (length " + VSDK.formatDouble(up.length()) + ")\n";
        msg = msg + "    . Vector FRONT = " + front + " (length " + VSDK.formatDouble(front.length()) + ")\n";
        msg = msg + "    . Vector LEFT = " + left + " (length " + VSDK.formatDouble(left.length()) + ")\n";
        msg = msg + "  - Reference frame with scales:\n";
        msg = msg + "    . Vector UP' = " + upWithScale + " (length " + VSDK.formatDouble(upWithScale.length()) + ")\n";
        msg = msg + "    . Vector FRONT' = " + frontWithScale + " (length " + VSDK.formatDouble(frontWithScale.length()) + ")\n";
        msg = msg + "    . Vector RIGHT' = " + rightWithScale + " (length " + VSDK.formatDouble(rightWithScale.length()) + ")\n";
        msg = msg + "  - fov = " + VSDK.formatDouble(fov) + "\n";
        msg = msg + "  - nearPlaneDistance = " + VSDK.formatDouble(nearPlaneDistance) + "\n";
        msg = msg + "  - farPlaneDistance = " + VSDK.formatDouble(farPlaneDistance) + "\n";
        msg = msg + "  - Viewport size in pixels = (" + VSDK.formatDouble(viewportXSize) + ", " + VSDK.formatDouble(viewportYSize) + ")\n";
        msg = msg + "  - Transformation * projection matrix:" + TP;

        //------------------------------------------------------------
        Matrix4x4d P;
        double leftDistance, rightDistance, upDistance, downDistance, aspect;

        P = new Matrix4x4d();
        aspect = viewportXSize / viewportYSize; 
        if ( projectionMode == PROJECTION_MODE_PERSPECTIVE ) {
            upDistance = nearPlaneDistance * Math.tan(degreesToRadians(fov/2));
            downDistance = -upDistance;
            leftDistance = aspect * downDistance;
            rightDistance = aspect * upDistance;
            P = P.frustumProjection(leftDistance, rightDistance,
                                    downDistance, upDistance,
                                    nearPlaneDistance, farPlaneDistance);
            msg = msg + "  - Projection matrix:" + P;
          }
          else if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            P = P.orthogonalProjection(-aspect/orthogonalZoom, 
                                       aspect/orthogonalZoom,
                                       -1/orthogonalZoom, 1/orthogonalZoom,
                                       nearPlaneDistance, farPlaneDistance);
            msg = msg + "  - Projection matrix:" + P;
        }

        //------------------------------------------------------------
        return msg;
    }

    /**
    Given `this` camera and the pixel (x, y) in its viewport, this method
    calculates an infinite plane that pass by the corresponding proyector
    ray origin and by the proyection plane (u, v) point, where (u, v) is
    the proyection of pixel (x, y). The plane is perpendicular to the v
    direction.
    @param x
    @param y
    @return a new plane as part of the 6 planes representing current camera's
    viewing volume
    */
    public InfinitePlane calculateUPlaneAtPixel(int x, int y)
    {
        // 1. Calculate the angle between the front vector and the plane
        updateVectors();
        double u = ((double)x - viewportXSize/2.0) / viewportXSize;
        return calculateUPlane(u);
    }

    /**
    Returns an outward pointing "horizontal" plane with respect to current
    camera (horizontal is left-right direction). Outwards means that the
    plane normal points outward the visualization volume / frustum.

    Camera visualization limits for u are inside the interval [-0.5, 0.5].

    PRE: updateVectors() must be called before this method if camera model
    is new or recently changed.
    @param u
    @return a new plane as part of the 6 planes representing current camera's
    viewing volume
    */
    public InfinitePlane calculateUPlane(double u)
    {
        if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            u /= orthogonalZoom;
            u *= 2*(viewportXSize/viewportYSize);
            Vector3Dd right = left.multiply(-1);
            right = right.normalized();
            if ( u > 0 ) {
                return new InfinitePlane(right, position.add(right.multiply(u)));
            }
            else {
                return new InfinitePlane(left, position.add(right.multiply(u)));
            }
        }

        if ( u == 0.0 ) {
            return new InfinitePlane(left, position);
        }

        Vector3Dd du = rightWithScale.multiply(u);
        Vector3Dd f = new Vector3Dd(front);
        Vector3Dd dir = du.add(frontWithScale);

        f = f.normalized();

        double alpha;

        dir = dir.normalized();

        alpha = Math.acos(f.dotProduct(dir));
        if ( u > 0 ) alpha *= -1;

        // 2. Calculate the plane normal
        Matrix4x4d R = new Matrix4x4d();
        Vector3Dd n;

        R = R.axisRotation(alpha, up);
        n = R.multiply(du);
        n = n.normalized();

        // 3. Build the plane and return
        InfinitePlane plane;

        plane = new InfinitePlane(n, position);

        return plane;
    }

    /**
    Given `this` camera and the pixel (x, y) in its viewport, this method
    calculates an infinite plane that pass by the corresponding proyector
    ray origin and by the projection plane (u, v) point, where (u, v) is
    the projection of pixel (x, y). The plane is perpendicular to the v
    direction.
    @param x
    @param y
    @return a new plane as part of the 6 planes representing current camera's
    viewing volume
    */
    public InfinitePlane calculateVPlaneAtPixel(int x, int y)
    {
        // 1. Calculate the angle between the front vector and the plane
        updateVectors();
        double v = ((viewportYSize - (double)y - 1) -  viewportYSize/2.0) / viewportYSize;
        return calculateVPlane(v);
    }

    /**
    PRE: updateVectors() must be called before this method if camera model
    is new or recently changed.
    @param v
    @return a new plane as part of the 6 planes representing current camera's
    viewing volume
    */
    public InfinitePlane calculateVPlane(double v)
    {
        if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            v /= orthogonalZoom;
            v *= 2;
            up = up.normalized();
            if ( v > 0 ) {
                return new InfinitePlane(up, position.add(up.multiply(v)));
            }
            else {
                Vector3Dd down = up.multiply(-1);
                return new InfinitePlane(down, position.add(up.multiply(v)));
            }
        }

        if ( v == 0.0 ) {
            return new InfinitePlane(up.multiply(-1), position);
        }

        Vector3Dd dv = upWithScale.multiply(v);
        Vector3Dd f = new Vector3Dd(front);
        Vector3Dd dir = dv.add(frontWithScale);

        f = f.normalized();

        double alpha;

        dir = dir.normalized();

        alpha = Math.acos(f.dotProduct(dir));
        if ( v > 0 ) alpha *= -1;

        // 2. Calculate the plane normal
        Matrix4x4d R = new Matrix4x4d();
        Vector3Dd n;

        R = R.axisRotation(alpha, left);
        n = R.multiply(dv);
        n = n.normalized();

        // 3. Build the plane and return
        InfinitePlane plane;

        plane = new InfinitePlane(n, position);

        return plane;
    }

    /**
    PRE: updateVectors() must be called before this method if camera model
    is new or recently changed.

    WARNING: This is currently considering only the perspective case!
    TODO: The paralel projection case!
    @return a new plane as part of the 6 planes representing current camera's
    viewing volume
    */
    public InfinitePlane calculateNearPlane()
    {
        InfinitePlane plane;

        Vector3Dd f = new Vector3Dd(front);
        f = f.normalized();
        Vector3Dd back = f.multiply(-1);
        f = f.multiply(nearPlaneDistance);
        Vector3Dd c = position.add(f);

        plane = new InfinitePlane(back, c);

        return plane;
    }

    /**
    PRE: updateVectors() must be called before this method if camera model
    is new or recently changed.

    WARNING: This is currently considering only the perspective case!
    TODO: The paralel projection case!
    @return a new plane as part of the 6 planes representing current camera's
    viewing volume
    */
    public InfinitePlane calculateFarPlane()
    {
        InfinitePlane plane;

        Vector3Dd f = new Vector3Dd(front);
        f = f.normalized();
        f = f.multiply(farPlaneDistance);
        Vector3Dd c = position.add(f);
        plane = new InfinitePlane(front, c);

        return plane;
    }

    /**
    Given a point in "clipping coordinates space", this method calculates
    a six bit opcode, as explained in [FOLE1992].6.5.3, suitable for use in the
    Cohen-Suterland line clipping algorithm, taking the input point in
    homogeneous space, as noted in [FOLE1992].6.5.4.

    Note that the "clipping coodinate space" is the result of transforming
    world coordinate space with the composed transform-project matrix for
    current camera, as returned by the `calculateProjectionMatrix` method.

    Note that in VSDK, the clipping space correspond to the frustum for
    the minmax cube from <-1, -1, -1> to <1, 1, 1>.

    WARNING: This algoritm FAILS when the point to be tested is in the
    plane passing through eye position of the camera and paralel to near 
    plane! In this case, W gets 0 value, and points are not correctly
    classified.
    \todo : check this method... currently disabled due to non working cases!
    */
    private int calculateOutcodeBits(Vector4Dd p)
    {
        int bits = 0x00;

        if ( p.w() > 0 ) {
            if ( p.x() >  p.w() ) bits |= OPCODE_RIGHT;
            if ( p.x() < -p.w() ) bits |= OPCODE_LEFT;
            if ( p.y() >  p.w() ) bits |= OPCODE_UP;
            if ( p.y() < -p.w() ) bits |= OPCODE_DOWN;
            if ( p.z() >  p.w() ) bits |= OPCODE_FAR;
            if ( p.z() < -p.w() ) bits |= OPCODE_NEAR;
        }
        else {
            if ( p.x() > -p.w() ) bits |= OPCODE_RIGHT;
            if ( p.x() <  p.w() ) bits |= OPCODE_LEFT;
            if ( p.y() > -p.w() ) bits |= OPCODE_UP;
            if ( p.y() <  p.w() ) bits |= OPCODE_DOWN;
            if ( p.z() > -p.w() ) bits |= OPCODE_FAR;
            if ( p.z() <  p.w() ) bits |= OPCODE_NEAR;
        }
        return bits;
    }

    private double fpd()
    {
        return (farPlaneDistance - nearPlaneDistance) / nearPlaneDistance;
    }

    /**
    Given a point in "clipping coordinates space", this method calculates
    a six bit opcode, as explained in [FOLE1992].6.5.3, suitable for use in the
    Cohen-Suterland line clipping algorithm.

    Note that in VSDK, the clipping space correspond to the frustum for
    the minmax cube from <-1, -1, -1> to <1, 1, 1>.

    WARNING: Currently is only implementing the perspective case!
    */
    private int calculateOutcodeBits(Vector3Dd p)
    {
        int bits = 0x00;

        if ( p.z() + p.x() - 1 > 0 ) bits |= OPCODE_RIGHT;
        if ( p.z() - p.x() - 1 > 0 ) bits |= OPCODE_LEFT;
        if ( p.z() + p.y() - 1 > 0 ) bits |= OPCODE_UP;
        if ( p.z() - p.y() - 1 > 0 ) bits |= OPCODE_DOWN;
        // Warning: near plane clipping
        if ( p.z() > 0 ) bits |= OPCODE_NEAR;
        if ( p.z() < -fpd() ) bits |= OPCODE_FAR;

        return bits;
    }

    /**
    Given a point in world space, this method calculates a six bit opcode,
    as explained in [FOLE1992].6.5.3, suitable for use in the Cohen-Suterland
    line clipping algorithm. The camera view volume should be represented
    by its six bounding planes.
    */
    private int calculateOutcodeBits(Vector3Dd p,
                                     InfinitePlane right, InfinitePlane left,
                                     InfinitePlane up, InfinitePlane down,
                                     InfinitePlane far, InfinitePlane near)
    {
        int bits = 0x00;

        if ( right.doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
             Geometry.OUTSIDE ) {
            bits |= OPCODE_RIGHT;
        }
        if ( left.doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
             Geometry.OUTSIDE ) {
            bits |= OPCODE_LEFT;
        }
        if ( up.doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
             Geometry.OUTSIDE) {
            bits |= OPCODE_UP;
        }
        if ( down.doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
             Geometry.OUTSIDE ) {
            bits |= OPCODE_DOWN;
        }
        if ( far.doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
             Geometry.OUTSIDE ) {
            bits |= OPCODE_FAR;
        }
        if ( near.doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
             Geometry.OUTSIDE ) {
            bits |= OPCODE_NEAR;
        }

        return bits;
    }

    /**
    This method implements the Cohen-Sutherland line clipping algorithm with
    respect to the view volume defined by current camera. Recieves the two
    line endpoints and accepts the line if any part of it lies inside the
    view volume.  In the case the line crosses the view volume, the new
    resulting endpoints are calculated and returned.

    This algorithm structure follows the one proposed in [FOLE1992].3.12.3,
    generalizing it to the 3D case, as noted in [FOLE1992].6.5.3.
    @param point0
    @param point1
    @return accepted if given 3D line has at least a segment inside current
    camera view volume, with the endpoints of that segment; not accepted if line
    is to be totally removed on an clipping operation
    */
    public ClippedLine3DResult clipLineCohenSutherlandPlanes(
        Vector3Dd point0, Vector3Dd point1)
    {
        //- Local variables definition ------------------------------------
        int outcode0;                // 6bit containment code for point0
        int outcode1;                // 6bit containment code for point1
        int outcodeout;              // Selected endpoint code for iteration
        Vector3Dd clippingMidPoint;   // Selected endpoint clipped for iteration
        Ray testRay;                 // Ray use for general line/plane clipping
        Vector3Dd dirFromP0ToP1;      // Temporary for testRay construction
        InfinitePlane rightPlane;    // 6 planes defining current camera
        InfinitePlane leftPlane;     //   view volume. Note that intersection
        InfinitePlane upPlane;       //   tests are done against these planes
        InfinitePlane downPlane;     //   using general case non-optimal
        InfinitePlane nearPlane;     //   intersections! This sould be
        InfinitePlane farPlane;      //   optimized
        InfinitePlane clippingPlane; // Selected plane for each iteration

        //- Algorithm initial state ---------------------------------------
        Vector3Dd clippedPoint0 = point0;
        Vector3Dd clippedPoint1 = point1;
        updateVectors();
        clippingMidPoint = new Vector3Dd();
        rightPlane = calculateUPlane(0.5);
        leftPlane = calculateUPlane(-0.5);
        upPlane = calculateVPlane(0.5);
        downPlane = calculateVPlane(-0.5);
        nearPlane = calculateNearPlane();
        farPlane = calculateFarPlane();
        outcode0 = calculateOutcodeBits(point0, rightPlane, leftPlane, 
                                      upPlane, downPlane, nearPlane, farPlane);
        outcode1 = calculateOutcodeBits(point1, rightPlane, leftPlane,
                                      upPlane, downPlane, nearPlane, farPlane);
        dirFromP0ToP1 = point1.subtract(point0);
        dirFromP0ToP1 = dirFromP0ToP1.normalized();

        //- Main Cohen-Sutherland iteration cycle (incremental clipping) --
        boolean linePasses = false; // Algorithm return value
        boolean done = false;       // Iteration exit condition
        do {
            //- Trivial cases: trivial accept and trivial reject ----------
            if ( outcode0 == 0x0 && outcode1 == 0x0 ) {
                linePasses = true;
                done = true;
            }
            else if ( (outcode0 & outcode1) != 0x0 ) {
                linePasses = false;
                done = true;
            }
            //- Iterative cases: clipping with each of the 6 planes -------
            else {
                if ( dirFromP0ToP1.length() < VSDK.EPSILON ) {
                    return new ClippedLine3DResult(false, clippedPoint0, clippedPoint1);
                }
                //--------------------------------------------------
                if ( outcode0 != 0 ) {
                    outcodeout = outcode0;
                  }
                  else {
                    outcodeout = outcode1;
                }
                testRay = new Ray(point0, dirFromP0ToP1);

                //--------------------------------------------------
                clippingPlane = null;
                if ( (OPCODE_UP & outcodeout) != 0x0 ) {
                    clippingPlane = upPlane;
                }
                else if ( (OPCODE_DOWN & outcodeout) != 0x0 ) {
                    clippingPlane = downPlane;
                }
                else if ( (OPCODE_LEFT & outcodeout) != 0x0 ) {
                    clippingPlane = leftPlane;
                }
                else if ( (OPCODE_RIGHT & outcodeout) != 0x0 ) {
                    clippingPlane = rightPlane;
                }
                else if ( (OPCODE_NEAR & outcodeout) != 0x0 ) {
                    // Warning: Why test with the contrary plane?
                    clippingPlane = farPlane;
                }
                else if ( (OPCODE_FAR & outcodeout) != 0x0 ) {
                    // Warning: Why test with the contrary plane?
                    clippingPlane = nearPlane;
                }
                else {
                    // Not possible: non implemented case!
                        Logger.reportMessage(this, VSDK.WARNING, 
                            "clipLineCohenSutherlandPlanes", 
                            "Unusal ray case, check code and data");
                }

                if ( clippingPlane != null ) {
                    Ray hit = clippingPlane.doIntersectionFirstHit(testRay);
                    if ( hit == null ) {
                        // The line only touches the view volume
                        return new ClippedLine3DResult(false, clippedPoint0, clippedPoint1);
                    }
                    clippingMidPoint = hit.getOrigin().add(
                        hit.getDirection().multiply(hit.getT()));
                    linePasses = true;
                }

                //--------------------------------------------------
                if ( outcodeout == outcode0 ) {
                    clippedPoint0 = clippingMidPoint;
                    outcode0 = calculateOutcodeBits(clippedPoint0,
                        rightPlane, leftPlane, upPlane, 
                        downPlane, nearPlane, farPlane);
                  }
                  else {
                    clippedPoint1 = clippingMidPoint;
                    outcode1 = calculateOutcodeBits(clippedPoint1,
                        rightPlane, leftPlane, upPlane, 
                        downPlane, nearPlane, farPlane);

                }
            }
        } while ( !done );

        return new ClippedLine3DResult(linePasses, clippedPoint0, clippedPoint1);
    }

    /**
    This method implements the Cohen-Sutherland line clipping algorithm with
    respect to the view volume defined by current camera. Recieves the two
    line endpoints and accepts the line if any part of it lies inside the
    view volume.  In the case the line crosses the view volume, the new
    resulting endpoints are calculated and returned.

    This algorithm structure follows the one proposed in [FOLE1992].3.12.3,
    generalizing it to the 3D case, as noted in [FOLE1992].6.5.3.

    The resulting clipped points are in the canonical volume reference, ready
    for projection.  If 3D clipped points are needed, they must be premultiplied
    by the inverse of the normalizingTransformation.
    @param point0
    @param point1
    @return accepted if at least a segment of the given 3D line is visible from
    current camera, with the endpoints of that segment
    */
    public ClippedLine3DResult clipLineCohenSutherlandCanonicVolume(
        Vector3Dd point0, Vector3Dd point1)
    {
        //- Local variables definition ------------------------------------
        int outcode0;                // 6bit containment code for point0
        int outcode1;                // 6bit containment code for point1
        int outcodeout;              // Selected endpoint code for iteration
        Vector3Dd clippingMidPoint;   // Selected endpoint clipped for iteration
        Ray testRay;                 // Ray use for general line/plane clipping
        Vector3Dd dirFromP0ToP1;      // Temporary for testRay construction
        double l;                    // Length of dirFromP0ToP1
        int planeId;                 // A number from 1 to 6 identifying which
                                     // plane intersection is being tested

        //- Algorithm initial state ---------------------------------------
        updateVectors();
        Vector3Dd clippedPoint0 = normalizingTransformation.multiply(point0);
        Vector3Dd clippedPoint1 = normalizingTransformation.multiply(point1);
        clippingMidPoint = new Vector3Dd();
        outcode0 = calculateOutcodeBits(clippedPoint0);
        outcode1 = calculateOutcodeBits(clippedPoint1);

        //- Main Cohen-Sutherland iteration cycle (incremental clipping) --
        boolean linePasses = false; // Algorithm return value
        boolean done = false;       // Iteration exit condition
        do {
            //- Trivial cases: trivial accept and trivial reject ----------
            if ( outcode0 == 0x0 && outcode1 == 0x0 ) {
                linePasses = true;
                done = true;
            }
            else if ( (outcode0 & outcode1) != 0x0 ) {
                linePasses = false;
                done = true;
            }

            //- Iterative cases: clipping with each of the 6 planes -------
            else {
                //--------------------------------------------------
                dirFromP0ToP1 = clippedPoint1.subtract(clippedPoint0);
                l = dirFromP0ToP1.length();
                if ( l < VSDK.EPSILON ) {
                    return new ClippedLine3DResult(false, clippedPoint0, clippedPoint1);
                }
                dirFromP0ToP1 = new Vector3Dd(
                    dirFromP0ToP1.x() / l,
                    dirFromP0ToP1.y() / l,
                    dirFromP0ToP1.z() / l
                );

                //--------------------------------------------------
                if ( outcode0 != 0 ) {
                    outcodeout = outcode0;
                  }
                  else {
                    outcodeout = outcode1;
                }
                testRay = new Ray(clippedPoint0, dirFromP0ToP1);

                //--------------------------------------------------
                planeId = 0;
                if ( (OPCODE_UP & outcodeout) != 0x0 ) {
                    planeId = 1; // up plane;
                }
                else if ( (OPCODE_DOWN & outcodeout) != 0x0 ) {
                    planeId = 2; // down plane;
                }
                else if ( (OPCODE_LEFT & outcodeout) != 0x0 ) {
                    planeId = 3; // left plane;
                }
                else if ( (OPCODE_RIGHT & outcodeout) != 0x0 ) {
                    planeId = 4; // right plane;
                }
                else if ( (OPCODE_NEAR & outcodeout) != 0x0 ) {
                    planeId = 5; // near plane
                }
                else if ( (OPCODE_FAR & outcodeout) != 0x0 ) {
                    planeId = 6; // far plane;
                }
                else {
                    // Not possible: non implemented case!
                        Logger.reportMessage(this, VSDK.WARNING, 
                            "clipLineCohenSutherlandCanonicVolume", 
                            "Unusal case, check code and data");
                }

                double de;
                de = (outcodeout == outcode1) ? -VSDK.EPSILON: VSDK.EPSILON;

                switch ( planeId ) {
                  case 1: // up plane
                    testRay = testRay.withT((l * (1 - clippedPoint0.z() - clippedPoint0.y())) / 
                          (clippedPoint1.z() - clippedPoint0.z() + 
                           clippedPoint1.y() - clippedPoint0.y()));
                    clippingMidPoint = testRay.getOrigin().add(
                        testRay.getDirection().multiply(testRay.getT()+de));
                    linePasses = true;
                    break;
                  case 2: // down plane
                    testRay = testRay.withT((l * (clippedPoint0.y() - clippedPoint0.z() +1)) / 
                          (clippedPoint1.z() - clippedPoint0.z() - 
                           clippedPoint1.y() + clippedPoint0.y()));
                    clippingMidPoint = testRay.getOrigin().add(
                        testRay.getDirection().multiply(testRay.getT()+de));
                    linePasses = true;
                    break;
                  case 3: // left plane
                    testRay = testRay.withT((l * (clippedPoint0.x() - clippedPoint0.z() +1)) / 
                          (clippedPoint1.z() - clippedPoint0.z() - 
                           clippedPoint1.x() + clippedPoint0.x()));
                    clippingMidPoint = testRay.getOrigin().add(
                        testRay.getDirection().multiply(testRay.getT()+de));
                    linePasses = true;
                    break;
                  case 4: // right plane
                    testRay = testRay.withT((l * (1 - clippedPoint0.z() - clippedPoint0.x())) / 
                          (clippedPoint1.z() - clippedPoint0.z() + 
                           clippedPoint1.x() - clippedPoint0.x()));
                    clippingMidPoint = testRay.getOrigin().add(
                        testRay.getDirection().multiply(testRay.getT()+de));
                    linePasses = true;
                    break;
                  case 5: // near plane
                    // Warning: near plane clipping
                    testRay = testRay.withT(( /*(1-nearPlaneDistance)*/ -clippedPoint0.z() * l) / 
                          (clippedPoint1.z() - clippedPoint0.z()));
                    clippingMidPoint = testRay.getOrigin().add(
                        testRay.getDirection().multiply(testRay.getT()+de));
                    linePasses = true;
                    break;
                  case 6: // far plane
                    testRay = testRay.withT((((-fpd()-
                             clippedPoint0.z()) * l) / 
                             (clippedPoint1.z() - clippedPoint0.z())));
                    clippingMidPoint = testRay.getOrigin().add(
                        testRay.getDirection().multiply(testRay.getT()+de));
                    linePasses = true;
                    break;
                }

                //--------------------------------------------------
                if ( outcodeout == outcode0 ) {
                    clippedPoint0 = clippingMidPoint;
                    outcode0 = calculateOutcodeBits(clippedPoint0);
                  }
                  else {
                    clippedPoint1 = clippingMidPoint;
                    outcode1 = calculateOutcodeBits(clippedPoint1);
                }
            }
        } while ( !done );

        return new ClippedLine3DResult(linePasses, clippedPoint0, clippedPoint1);
    }

    /**
    PRE: updateVectors() must be called before this method if camera model
    is new or recently changed.
    @param worldPosition point to project, in world coordinates
    @return the projected point in viewport pixel coordinates (z is 0), or
    null if it lies outside the viewport or behind the camera
    */
    public Vector3Dd projectPoint(Vector3Dd worldPosition) {
        if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            Vector3Dd pixel = projectPointUsingRayMethod(worldPosition);

            return pixel.x() < 0.0 || pixel.x() > viewportXSize ||
                pixel.y() < 0.0 || pixel.y() > viewportYSize ? null : pixel;
        }

        Vector3Dd p = getNormalizingTransformation().multiply(worldPosition);
        // Distance to the center of projection, which is at <0, 0, 1>
        double depth = 1.0 - p.z();

        if ( depth <= 0.0 ) {
            return null;
        }
        p = new Vector3Dd(p.x() / depth, p.y() / depth, 0.0);

        if ( p.x() < -1.0 || p.x() > 1.0 || p.y() < -1.0 || p.y() > 1.0 ) {
            return null;
        }

        return new Vector3Dd(
            (p.x() + 1.0)/2.0 * getViewportXSize(),
            getViewportYSize() - (p.y() + 1.0)/2.0 * getViewportYSize(),
            0.0);
    }

    /**
    Given a point `inPoint` in world coordinates, this method calculates a
    pixel's  coordinate in viewport space (in the form <u, v, 0>).

    Note that the integer part of the returned `outProjected` point (in
    its x and y coordinates) can be used as an input to a putPixel type
    image operation for display, and the same coordinate as double, is
    usefull as an input for antialiased versions of line rasterizers.

    This method is fundamental for visualization operations, where some
    examples includes but are not limited to:
    - Given two (previously clipped) line endpoints in world space, 
      projected positions can be used for 2D line drawing for wireframe
      and hidden line rendering algorithms (caligraphic phase prior to
      2D rasterizing).
    - For interaction techniques, 2D feedback over 2D visualization.
    - As part of complex interaction techniques involving a 3D point image
      in camera viewport, for example to calculate relative movement in 3D
      with respect to aparent current view from camera.
    - When estimating the projected area of a polygon from camera's point
      of view, for example as part of a level of detail selection criteria.

    TODO: Current implementation is suspicious. It should use a simple
    multiplication of point with projection matrix... but this idea is not
    working.
    @param inPoint point to project, in world coordinates
    @return the projected point in viewport pixel coordinates (z is 0), or
    null if the point can not be projected (it is not in front of the camera).
    The projection of a visible point is inside the viewport, other points are
    projected outside it.
    */
    public Vector3Dd projectPointUsingRayMethod(Vector3Dd inPoint)
    {
        // 1. Calculate vectors
        Vector3Dd upCopy = null;
        Vector3Dd rightCopy = null;
        double fovFactor;
        double scaleFactor;

        fovFactor = viewportXSize/viewportYSize;
        updateVectors(); // Should be made a prerequisite for efficiency!

        // 2. Calculate projection plane
        Vector3Dd p;
        Vector3Dd center;
        InfinitePlane viewPlane;

        center = new Vector3Dd(front);
        p = getPosition();
        center = center.normalized();
        center = center.add(p);
        viewPlane = new InfinitePlane(front.multiply(-1), center);

        // 3. Calculate projected global coordinates XYZ
        Vector3Dd projected;

        if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            projected = (viewPlane.projectPoint(inPoint).subtract(center)).multiply(orthogonalZoom);
        }
        else {
            // 3.1. Vector calculation for perspective case
            upCopy = new Vector3Dd(up);
            rightCopy = new Vector3Dd(left.multiply(-1));
            scaleFactor = 1.0/Math.tan(degreesToRadians(fov/2));
            upCopy = upCopy.normalized();
            upCopy = upCopy.multiply(scaleFactor);
            rightCopy = rightCopy.normalized();
            rightCopy = rightCopy.multiply(scaleFactor).multiply(1/fovFactor);

            // 3.2. Calculate projector for perspective case
            Ray r;
            r = new Ray(p, inPoint.subtract(p));

            // 3.3. Project point in view plane from perspective eyepoint
            Ray hit = viewPlane.doIntersectionFirstHit(r);
            if ( hit == null ||
                 r.getDirection().length() < VSDK.EPSILON ) {
                return null;
            }
            projected = hit.getOrigin().add(hit.getDirection().multiply(hit.getT())).subtract(center);
        }

        // 4. Scale point to viewport
        double x;
        double y;

        if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
            x = viewportXSize/2 + (projected.dotProduct(left.multiply(-1)))/(2*fovFactor)*viewportXSize;
            y = (((projected.dotProduct(up)*-1)+1)/2)*viewportYSize;
        }
        else {
            x = (projected.dotProduct(rightCopy)/2+0.5)*viewportXSize;
            y = (1-(projected.dotProduct(upCopy)/2+0.5))*viewportYSize;
        }

        return new Vector3Dd(x, y, 0.0);
    }

    /**
    Return 6 outward pointing planes bounding the view volume / frustum
    for current camera.
    PRE: updateVectors method should be called before calling this method.
    @return return a set of 6 planes, representing the current cameras view
    volume
    */
    public InfinitePlane[] getBoundingPlanes()
    {
        InfinitePlane planes[];

        planes = new InfinitePlane[6];

        planes[0] = calculateUPlane(-0.5);
        planes[1] = calculateUPlane(0.5);
        planes[2] = calculateVPlane(-0.5);
        planes[3] = calculateVPlane(0.5);
        planes[4] = calculateNearPlane();
        planes[5] = calculateFarPlane();

        return planes;
    }

    /**
    Given a point description of a paralelogram or other convex polyhedra 
    this method determines if that paralelogram is visible.
    In other words, this method determines if the paralelogram and the
    view volume intersects.
    @param cornerCoordinates
    @return if a convex polyhedra for given point set can be visible from
    current camera
    */
    public boolean
    boundingConvexPolyhedraIsVisible(Vector3Dd[] cornerCoordinates)
    {
        InfinitePlane[] viewVolumePlanes = getBoundingPlanes();

        int i, j;
        boolean isOutside;
        Vector3Dd p;

        for ( i = 0; i < 6; i++ ) {
            isOutside = true;
            for ( j = 0; j < cornerCoordinates.length; j++ ) {
                p = cornerCoordinates[j];
                if ( viewVolumePlanes[i].doContainmentTestHalfSpace(p, VSDK.EPSILON) ==
                     Geometry.INSIDE ) {
                    isOutside = false;
                    break;
                }
            }
            if ( isOutside ) return false;
        }

        return true;
    }

    public void clone(Camera other) {
        this.focalDistance = other.focalDistance;
        this.projectionMode = other.projectionMode;
        this.fov = other.fov;
        this.orthogonalZoom = other.orthogonalZoom;
        this.nearPlaneDistance = other.nearPlaneDistance;
        this.farPlaneDistance = other.farPlaneDistance;
        this.viewportXSize = other.viewportXSize;
        this.viewportYSize = other.viewportYSize;
        this.up = other.up;
        this.front = other.front;
        this.left = other.left;
        this.position = other.position;
        this.name = other.name;
        this.frontWithScale = other.frontWithScale;
        this.upWithScale = other.upWithScale;
        this.rightWithScale = other.rightWithScale;
        this.normalizingTransformation = other.normalizingTransformation;
        markModified();
    }

    /**
    Given a point in screen coordinates (x, y, 0), for example from a user
    generated mouse click, this method calculates the corresponding 3D point
    such as when located in the unit square (from <-0.5, -0.5, 0> to 
    <0.5, 0.5, 0>) the projected point is localized visually on the given
    input viewport coordinate if camera is at OpenGL compatible neutral
    configuration (at position 0, 0, 2, looking down to position 0, 0, 0 with
    up vector 0, 1, 0).
    
    When configuring graphics library to draw on viewport coordinates is
    recommended to not use this method, but viewport2UnitSquareTransform.
    @param inViewportPoint
    @return the point in the unit square
    */
    public Vector3Dd convertViewportPointToUnitSquare(final Vector3Dd inViewportPoint)
    {
        double a = 1.0 / (viewportXSize);
        double f = -1.0 / (viewportYSize);
        double d = -0.5;
        double h = 0.5;
        return new Vector3Dd(
            a * inViewportPoint.x() + d,
            f * inViewportPoint.y() + h,
            0);
    }

    /**
    Creates a transformation matrix to convert points in the unit square
    (from <-0.5, -0.5, 0> to <0.5, 0.5, 0>) viewport coordinates.
    @return 
    */
    public Matrix4x4d
    viewport2UnitSquareTransform()
    {
        Matrix4x4d T;
        T = new Matrix4x4d();
        
        double a = 1.0 / (viewportXSize);
        double f = -1.0 / (viewportYSize);
        double d = -0.5;
        double h = 0.5;

        T = T.withVal(0, 0, a);
        T = T.withVal(1, 1, f);
        T = T.withVal(0, 3, d);
        T = T.withVal(1, 3, h);

        return T;
    }

    /**
    Result of clipping a 3D line: its endpoints are the ones of the visible
    segment when the line is accepted, and have no meaning otherwise.
    */
    public record ClippedLine3DResult(
        boolean accepted, Vector3Dd clipped0, Vector3Dd clipped1)
    {
    }
}
