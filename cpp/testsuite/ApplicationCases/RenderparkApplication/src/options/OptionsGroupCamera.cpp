#include <cstdlib>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/commandLineOptions/OptionParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "options/OptionsGroupCamera.h"

const Vector3Dd OptionsGroupCamera::DEFAULT_CAMERA_EYE_POSITION(10.0, 0.0, 0.0);
const Vector3Dd OptionsGroupCamera::DEFAULT_CAMERA_LOOK_POSITION(0.0, 0.0, 0.0);
const Vector3Dd OptionsGroupCamera::DEFAULT_CAMERA_UP_DIRECTION(0.0, 0.0, 1.0);
Vector3Dd OptionsGroupCamera::eyePositionOption;
Vector3Dd OptionsGroupCamera::lookPositionOption;
Vector3Dd OptionsGroupCamera::upDirectionOption;
double OptionsGroupCamera::fieldOfViewOption = 0.0;

bool
OptionsGroupCamera::setCamera(
    Camera *camera,
    const Vector3Dd &eyePosition,
    const Vector3Dd &lookPosition,
    const Vector3Dd &upDirection,
    double fieldOfView,
    int imageWidth,
    int imageHeight,
    double epsilon)
{
    const Vector3Dd viewDirection = lookPosition.subtract(eyePosition);
    if ( viewDirection.length() < epsilon ) {
        Logger::reportMessage("OptionsGroupCamera", Logger::ERROR, "setCamera", "eye point and look-point coincide");
        return false;
    }
    if ( viewDirection.crossProduct(upDirection).length() < epsilon * viewDirection.length() ) {
        Logger::reportMessage("OptionsGroupCamera", Logger::ERROR, "setCamera", "up-direction and viewing direction coincide");
        return false;
    }

    // The camera field of view is the full vertical angle
    double verticalFov = fieldOfView;
    if ( imageWidth < imageHeight ) {
        verticalFov = java::Math::atan(java::Math::tan(fieldOfView * M_PI / 180.0) *
            static_cast<double>(imageHeight) / static_cast<double>(imageWidth)) * 180.0 / M_PI;
    }

    camera->setPosition(eyePosition);
    camera->setFocusedPositionDirect(lookPosition);
    camera->setUpMaintainingOrthogonality(upDirection);
    camera->setFov(2.0 * verticalFov);
    camera->updateViewportResize(imageWidth, imageHeight);
    return true;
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
    TypedOption<Vector3Dd> eyePointOpt = {"-eyepoint", &eyePositionOption, 3, nullptr, OptionsGroupCamera::parseVector3};
    TypedOption<Vector3Dd> centerOpt = {"-center", &lookPositionOption, 3, nullptr, OptionsGroupCamera::parseVector3};
    TypedOption<Vector3Dd> upDirOpt = {"-updir", &upDirectionOption, 3, nullptr, OptionsGroupCamera::parseVector3};
    TypedOption<double> fovOpt = {"-fov", &fieldOfViewOption, 1, nullptr, nullptr};
    OptionBase cameraOptions[] = {
        REGISTER_OPTION(Vector3Dd, eyePointOpt, 4),
        REGISTER_OPTION(Vector3Dd, centerOpt, 4),
        REGISTER_OPTION(Vector3Dd, upDirOpt, 3),
        REGISTER_OPTION(double, fovOpt, 4)
    };

    eyePositionOption = DEFAULT_CAMERA_EYE_POSITION;
    lookPositionOption = DEFAULT_CAMERA_LOOK_POSITION;
    upDirectionOption = DEFAULT_CAMERA_UP_DIRECTION;
    fieldOfViewOption = DEFAULT_CAMERA_FIELD_OF_VIEW;
    OptionGroup cameraGroups[] = {
        OptionGroup("camera", cameraOptions, 4)
    };
    OptionParser<OptionBase>::parse(argc, argv, cameraGroups, 1);

    if ( !setCamera(camera, eyePositionOption, lookPositionOption, upDirectionOption, fieldOfViewOption,
                    imageWidth, imageHeight, epsilon) ) {
        setCamera(camera, DEFAULT_CAMERA_EYE_POSITION, DEFAULT_CAMERA_LOOK_POSITION, DEFAULT_CAMERA_UP_DIRECTION,
                  DEFAULT_CAMERA_FIELD_OF_VIEW, imageWidth, imageHeight, epsilon);
    }
}

bool
OptionsGroupCamera::parseVector3(int argc, char **argv, Vector3Dd &value) {
    if ( argc < 3 || argv == nullptr || argv[0] == nullptr || argv[1] == nullptr || argv[2] == nullptr ) {
        return false;
    }
    char *endPointer = nullptr;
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
