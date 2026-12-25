#ifndef __WRL_CAMERA_MAPPING__
#define __WRL_CAMERA_MAPPING__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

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
class WrlCameraMapping {
  private:
    static const double DEFAULT_FIELD_OF_VIEW;

  public:
    /**
    Aims the camera as the Viewpoint: its position, orientation and field
    of view. Projection mode, near and far distances and viewport stay.
    @param placement from the coordinates of the Viewpoint to the ones of
    the camera; it may scale and shear, but must not be singular
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static void applyViewpoint(
        const Vector3Dd &position,
        const Vector3Dd &axis,
        double angle,
        double fieldOfView,
        const Matrix4x4d &placement,
        Camera *cameraRef);

    /**
    The Viewpoint that shows what the camera shows.
    @param toViewpoint from the coordinates of the camera to the ones the
    Viewpoint is written in
    @param axisRef a unit axis; (0, 0, 1) for no rotation
    @param angleRef in [0, pi]
    */
    /// BORROW: `positionRef`, `axisRef`, `angleRef`, `fieldOfViewRef`: valid during the call; never
    /// deleted here.
    static void computeViewpoint(
        const Camera &camera,
        const Matrix4x4d &toViewpoint,
        Vector3Dd *positionRef,
        Vector3Dd *axisRef,
        double *angleRef,
        double *fieldOfViewRef);

    /// Vertical field of view in degrees, of a VRML fieldOfView seen through a viewport of that aspect (width / height)
    static double verticalDegrees(double fieldOfView, double aspect);
    /// The VRML fieldOfView of a vertical field of view in degrees and a viewport aspect
    static double fieldOfViewOf(double verticalDegrees, double aspect);
    /// 45 degrees, the default of Viewpoint
    static double getDefaultFieldOfView();
};

#endif
