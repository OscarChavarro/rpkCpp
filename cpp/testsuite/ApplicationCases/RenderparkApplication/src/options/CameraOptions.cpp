#include <cmath>

#include "java/lang/Math.h"
#include "options/CameraOptions.h"

const double CameraOptions::DEFAULT_FIELD_OF_VIEW = 22.5;

CameraOptions::CameraOptions():
    CommandLineOptionGroup("camera", "Camera options"),
    position("camera-position", "X Y Z", "Position of the eye.", Vector3Dd(10.0, 0.0, 0.0)),
    focus("camera-focus", "X Y Z", "Point the camera looks at.", Vector3Dd(0.0, 0.0, 0.0)),
    up("camera-up", "X Y Z", "Up direction of the view.", Vector3Dd(0.0, 0.0, 1.0)),
    fieldOfView("camera-fov", "DEGREES", "Half of the field of view, along the shorter side of the image.",
        DEFAULT_FIELD_OF_VIEW)
{
    fieldOfView.setRange(0.0, 90.0);
    addOption(position);
    addOption(focus);
    addOption(up);
    addOption(fieldOfView);
}

java::String
CameraOptions::checkView(double epsilon) const {
    const Vector3Dd viewDirection = focus.getValue().subtract(position.getValue());
    if ( viewDirection.length() < epsilon ) {
        return java::String("the camera position and focus coincide (--camera-position, --camera-focus)");
    }
    if ( viewDirection.crossProduct(up.getValue()).length() < epsilon * viewDirection.length() ) {
        return java::String("the camera up direction is parallel to the view (--camera-up)");
    }
    return java::String("");
}

void
CameraOptions::applyTo(Camera *camera, int imageWidth, int imageHeight) const {
    // The camera field of view is the full vertical angle
    const double fov = fieldOfView.getValue();
    double verticalFov = fov;
    if ( imageWidth < imageHeight ) {
        verticalFov = java::Math::atan(java::Math::tan(fov * M_PI / 180.0) *
            static_cast<double>(imageHeight) / static_cast<double>(imageWidth)) * 180.0 / M_PI;
    }
    camera->setPosition(position.getValue());
    camera->setFocusedPositionDirect(focus.getValue());
    camera->setUpMaintainingOrthogonality(up.getValue());
    camera->setFov(2.0 * verticalFov);
    camera->updateViewportResize(imageWidth, imageHeight);
}
