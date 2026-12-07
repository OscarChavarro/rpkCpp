#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __OPTIONS_GROUP_CAMERA__
#define __OPTIONS_GROUP_CAMERA__

#include "vsdk/toolkit/environment/camera/Camera.h"

/**
Camera options: -eyepoint, -center, -updir and -fov. The field of view is
RenderPark's, half the angle on the smaller side of the image in degrees.
*/
class OptionsGroupCamera {
    #define DEFAULT_CAMERA_FIELD_OF_VIEW ((double)22.5)

  private:
    static const Vector3Dd DEFAULT_CAMERA_EYE_POSITION;
    static const Vector3Dd DEFAULT_CAMERA_LOOK_POSITION;
    static const Vector3Dd DEFAULT_CAMERA_UP_DIRECTION;

    // Values read by the camera options
    static Vector3Dd eyePositionOption;
    static Vector3Dd lookPositionOption;
    static Vector3Dd upDirectionOption;
    static double fieldOfViewOption;

    static bool parseVector3(int argc, char **argv, Vector3Dd &value);

  public:
    static void cameraParseOptions(
        int *argc,
        char **argv,
        Camera *camera,
        int imageWidth,
        int imageHeight,
        double epsilon);

    /**
    Places the camera at the eye position looking at the look position, with
    the up direction made orthogonal to the viewing direction, the viewport
    of the image and the vertical field of view that gives the RenderPark
    field of view (half the angle on the smaller image side, in degrees)
    */
    static bool setCamera(
        Camera *camera,
        const Vector3Dd &eyePosition,
        const Vector3Dd &lookPosition,
        const Vector3Dd &upDirection,
        double fieldOfView,
        int imageWidth,
        int imageHeight,
        double epsilon);
};

#endif
