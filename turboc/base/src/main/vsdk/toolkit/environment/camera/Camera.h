#ifndef __CAMERA__
#define __CAMERA__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Entity.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
class CameraSnapshot;

class Camera : public Entity {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    enum {
        OPCODE_FAR = (0x01 << 1),
        OPCODE_NEAR = (0x01 << 2),
        OPCODE_RIGHT = (0x01 << 3),
        OPCODE_LEFT = (0x01 << 4),
        OPCODE_UP = (0x01 << 5),
        OPCODE_DOWN = (0x01 << 6)
    };

    enum {
        PROJECTION_MODE_ORTHOGONAL = 4,
        PROJECTION_MODE_PERSPECTIVE = 5
    };

    Camera();
    Camera(const Camera& other);

    Matrix4x4d getNormalizingTransformation() const;
    long getModificationVersion() const;

    String getName() const;
    void setName(const String& name);

    double getViewportXSize() const;
    double getViewportYSize() const;

    Vector3Dd getPosition() const;
    void setPosition(const Vector3Dd& pos);

    Vector3Dd getFocusedPosition() const;
    void setFocusedPositionDirect(const Vector3Dd& focusedPosition);
    void setFocusedPositionMaintainingOrthogonality(const Vector3Dd& focusedPosition);

    Vector3Dd getUp() const;
    Vector3Dd getFrontWithScale() const;
    Vector3Dd getUpWithScale() const;
    Vector3Dd getRightWithScale() const;
    Vector3Dd getFront() const;
    Vector3Dd getLeft() const;

    void setUpDirect(const Vector3Dd& up);
    void setLeftDirect(const Vector3Dd& left);
    void setUpMaintainingOrthogonality(const Vector3Dd& up);

    double getFov() const;
    void setFov(double fov);

    double getNearPlaneDistance() const;
    void setNearPlaneDistance(double nearPlaneDistance);

    double getFarPlaneDistance() const;
    void setFarPlaneDistance(double farPlaneDistance);

    int getProjectionMode() const;
    void setProjectionMode(int projectionMode);

    double getOrthogonalZoom() const;
    void setOrthogonalZoom(double orthogonalZoom);

    void updateViewportResize(int dx, int dy);
    void updateVectors();

    void setRotation(const Matrix4x4d& R);
    Matrix4x4d getRotation() const;

    Matrix4x4d calculateViewVolumeMatrix() const;
    Matrix4x4d calculateTransformationMatrix() const;
    Matrix4x4d calculateProjectionMatrix() const;

    /**
    Projects a point in world coordinates to the viewport of this camera,
    by intersecting its projector ray with the view plane (see the Java
    version for applications and notes).
    @param inPoint point to project, in world coordinates
    @param outProjectedRef the projected point in viewport pixel coordinates
    (z is 0), when the projection is valid
    @return false if the point can not be projected, because it is not in
    front of the camera (the Java version returns null). The projection of a
    visible point is inside the viewport, other points are projected outside it.
    */
    /// BORROW: `outProjectedRef`: valid during the call; never deleted here.
    BOOLEAN projectPointUsingRayMethod(const Vector3Dd& inPoint,
                                    Vector3Dd* outProjectedRef);

    /**
    PRE: updateVectors() must be called before this method if camera model
    is new or recently changed.
    @param worldPosition point to project, in world coordinates
    @param outPixelRef the projected point in viewport pixel coordinates (z is
    0), when it is projected
    @return FALSE if it lies outside the viewport or behind the camera (the
    Java version returns null)
    */
    /// BORROW: `outPixelRef`: valid during the call; never deleted here.
    BOOLEAN projectPoint(const Vector3Dd& worldPosition, Vector3Dd* outPixelRef);

    /// OWN (return): new array; the caller deletes it with `delete[]`.
    float* toColumnMajorFloatArray() const;

    String toString() const;
    /// OWN (return): new object; the caller deletes it.
    CameraSnapshot* exportToCameraSnapshot() const;
    /// OWN (return): new object; the caller deletes it.
    CameraSnapshot* exportToCameraSnapshot(int viewportXSize, int viewportYSize) const;

private:
    Vector3Dd up;
    Vector3Dd front;
    Vector3Dd left;
    Vector3Dd position;
    double focalDistance;
    int projectionMode;

    double fov;
    double orthogonalZoom;
    double nearPlaneDistance;
    double farPlaneDistance;

    String name;

    double viewportXSize;
    double viewportYSize;

    Vector3Dd frontWithScale, upWithScale, rightWithScale;
    Matrix4x4d normalizingTransformation;
    long modificationVersion;

    void markModified();
    Vector3Dd orthogonalLeft(const Vector3Dd& referenceUp) const;
};


#endif
