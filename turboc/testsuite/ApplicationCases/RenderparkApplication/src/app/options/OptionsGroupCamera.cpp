#include <stdlib.h>

#include "vsdk/toolkit/common/commandLineOptions/OptionParser.h"
#include "app/options/OptionsGroupCamera.h"

const Vector3Dd OptionsGroupCamera::DEFAULT_CAMERA_EYE_POSITION(10.0, 0.0, 0.0);
const Vector3Dd OptionsGroupCamera::DEFAULT_CAMERA_LOOK_POSITION(0.0, 0.0, 0.0);
const Vector3Dd OptionsGroupCamera::DEFAULT_CAMERA_UP_DIRECTION(0.0, 0.0, 1.0);
const ColorRgb OptionsGroupCamera::DEFAULT_BACKGROUND_COLOR(0.0, 0.0, 0.0);
Camera OptionsGroupCamera::cameraState;

void
OptionsGroupCamera::cameraSetEyePositionOption(Vector3Dd &val) {
    cameraState.setEyePosition(val.x(), val.y(), val.z(), VSDK::EPSILON);
}

void
OptionsGroupCamera::cameraSetLookPositionOption(Vector3Dd &val) {
    cameraState.setLookPosition(val.x(), val.y(), val.z(), VSDK::EPSILON);
}

void
OptionsGroupCamera::cameraSetUpDirectionOption(Vector3Dd &val) {
    cameraState.setUpDirection(val.x(), val.y(), val.z(), VSDK::EPSILON);
}

void
OptionsGroupCamera::cameraSetFieldOfViewOption(double &val) {
    cameraState.setFieldOfView(val, VSDK::EPSILON);
}

void
OptionsGroupCamera::cameraDefaults(Camera *camera, int imageWidth, int imageHeight, double epsilon) {
    Vector3Dd eyePosition = DEFAULT_CAMERA_EYE_POSITION;
    Vector3Dd lookPosition = DEFAULT_CAMERA_LOOK_POSITION;
    Vector3Dd upDirection = DEFAULT_CAMERA_UP_DIRECTION;
    ColorRgbMutable backgroundColorSelected = ColorRgbMutable(DEFAULT_BACKGROUND_COLOR.getR(), DEFAULT_BACKGROUND_COLOR.getG(), DEFAULT_BACKGROUND_COLOR.getB());

    camera->set(
        &eyePosition,
        &lookPosition,
        &upDirection,
        DEFAULT_CAMERA_FIELD_OF_VIEW,
        imageWidth,
        imageHeight,
        &backgroundColorSelected,
        epsilon);
}

void
OptionsGroupCamera::cameraParseOptions(
        int *argc,
        char **argv,
        Camera *camera,
        int imageWidth,
        int imageHeight,
        double epsilon)
{
    TypedOption<Vector3Dd> eyePointOpt("-eyepoint", &cameraState.eyePosition, 3, OptionsGroupCamera::cameraSetEyePositionOption, OptionsGroupCamera::parseVector3);
    TypedOption<Vector3Dd> centerOpt("-center", &cameraState.lookPosition, 3, OptionsGroupCamera::cameraSetLookPositionOption, OptionsGroupCamera::parseVector3);
    TypedOption<Vector3Dd> upDirOpt("-updir", &cameraState.upDirection, 3, OptionsGroupCamera::cameraSetUpDirectionOption, OptionsGroupCamera::parseVector3);
    TypedOption<double> fovOpt("-fov", &cameraState.fieldOfVision, 1, OptionsGroupCamera::cameraSetFieldOfViewOption, NULL);
    OptionBase cameraOptions[] = {
        REGISTER_OPTION(Vector3Dd, eyePointOpt, 4),
        REGISTER_OPTION(Vector3Dd, centerOpt, 4),
        REGISTER_OPTION(Vector3Dd, upDirOpt, 3),
        REGISTER_OPTION(double, fovOpt, 4)
    };

    OptionsGroupCamera::cameraDefaults(&cameraState, imageWidth, imageHeight, epsilon);
    OptionGroup cameraGroups[] = {
        OptionGroup("camera", cameraOptions, 4)
    };
    OptionParser<OptionBase>::parse(argc, argv, cameraGroups, 1);
    *camera = cameraState;
}

bool
OptionsGroupCamera::parseVector3(int argc, char **argv, Vector3Dd &value) {
    if ( argc < 3 || argv == NULL || argv[0] == NULL || argv[1] == NULL || argv[2] == NULL ) {
        return false;
    }
    char *endPointer = NULL;
    value = value.withX(strtod(argv[0], &endPointer));
    if ( endPointer == argv[0] || *endPointer != '\0' ) {
        return false;
    }
    value = value.withY(strtod(argv[1], &endPointer));
    if ( endPointer == argv[1] || *endPointer != '\0' ) {
        return false;
    }
    value = value.withZ(strtod(argv[2], &endPointer));
    if ( endPointer == argv[2] || *endPointer != '\0' ) {
        return false;
    }
    return true;
}
