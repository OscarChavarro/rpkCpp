#ifndef __CAMERA__
#define __CAMERA__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/scene/Plane.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

class Camera {
  public:
    static constexpr int NUMBER_OF_VIEW_PLANES = 4;

    Vector3Dd eyePosition; // Virtual camera position in 3D space
    Vector3Dd lookPosition; // Focus point of camera
    Vector3Dd upDirection; // Direction pointing upward
    double viewDistance; // Distance from eye point to focus point
    double fieldOfVision; // Field of view, horizontal and vertical, in degrees
    double horizontalFov;
    double verticalFov;
    double near; // Far clipping plane distance
    double far; // Far clipping plane distance
    int xSize; // Horizontal resolution
    int ySize; // Vertical resolution
    Vector3Dd X; // Eye coordinate system: X = right
    Vector3Dd Y; // Eye coordinate system: Y = down
    Vector3Dd Z; // Eye coordinate system: Z = viewing direction
    ColorRgb background; // Window background color
    int changed; // True when camera position has been updated
    double pixelWidth;
    double pixelHeight;
    double pixelWidthTangent;
    double pixelHeightTangent;
    Plane viewPlanes[NUMBER_OF_VIEW_PLANES]; // Clipping planes

    Camera();

    void
    set(
        const Vector3Dd *inEyePosition,
        const Vector3Dd *inLoopPosition,
        const Vector3Dd *inUpDirection,
        double inFieldOfVision,
        int inXSize,
        int inYSize,
        const ColorRgb *inBackground,
        double epsilon);

    void setEyePosition(double x, double y, double z, double epsilon);
    void setLookPosition(double x, double y, double z, double epsilon);
    void setUpDirection(double x, double y, double z, double epsilon);
    void setFieldOfView(double fieldOfView, double epsilon);
    void fitClippingPlanes(const AxisAlignedBoundingBox &sceneBounds, double epsilon);
    static void transformBoundingBox(const AxisAlignedBoundingBox &sourceBoundingBox, const Matrix4x4d &transform, AxisAlignedBoundingBox *transformedBoundingBox, double epsilon);
    static Matrix4x4d projectionMatrixFromBoundingBox(const AxisAlignedBoundingBox &boundingBox);
    static Matrix4x4d lookAtMatrix(const Vector3Dd &eye, const Vector3Dd &centre, const Vector3Dd &up, double epsilon);
    static Matrix4x4d perspectiveMatrix(double fieldOfViewInRadians, double aspect, double near, double far);

  private:
    void computeClippingPlanes(double epsilon);
    Camera *complete(double epsilon);
};

#endif
