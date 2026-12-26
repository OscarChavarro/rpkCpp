#ifndef RPK_CAMERA_RAYS_GLSL
#define RPK_CAMERA_RAYS_GLSL

#include "renderPark/sceneTables.glsl"

// The primary rays of RenderPark: VITRAL's CameraRaySampler::generateDirection
// (perspective) followed by Vector3Dd::normalized(epsilon), with the same
// operations in the same order.

rvec3 cameraEye()
{
    return readNumbers3(CAMERA_EYE);
}

// CameraRaySampler::generateDirection: the direction through the image point
// (x, y), before its normalization; pixel (0, 0) is the top left one, and a
// pixel spans one unit
rvec3 cameraRawDirection(real x, real y)
{
    real width = numbers[CAMERA_VIEWPORT_X_SIZE];
    real height = numbers[CAMERA_VIEWPORT_Y_SIZE];
    real depth = numbers[CAMERA_DEPTH];
    rvec3 front = readNumbers3(CAMERA_FRONT);
    rvec3 right = readNumbers3(CAMERA_RIGHT_WITH_SCALE);
    rvec3 up = readNumbers3(CAMERA_UP_WITH_SCALE);
    precise real u = (x - width / real(2.0)) / width;
    precise real v = ((height - y) - height / real(2.0)) / height;
    precise rvec3 direction = rvec3(
        (right.x * u + up.x * v) / depth + front.x,
        (right.y * u + up.y * v) / depth + front.y,
        (right.z * u + up.z * v) / depth + front.z);
    return direction;
}

// Unit direction through the image point (x, y)
rvec3 cameraDirection(real x, real y)
{
    precise rvec3 direction = cameraRawDirection(x, y);
    // Vector3Dd::normalized(epsilon), through multiplyByInverse
    precise real length = sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    real epsilon = numbers[CAMERA_EPSILON];
    precise real factor = length < -epsilon || length > epsilon ? real(1.0) / length : real(1.0);
    precise rvec3 unit = rvec3(factor * direction.x, factor * direction.y, factor * direction.z);
    return unit;
}

#endif
