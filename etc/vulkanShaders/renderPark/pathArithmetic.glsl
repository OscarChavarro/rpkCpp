#ifndef RPK_PATH_ARITHMETIC_GLSL
#define RPK_PATH_ARITHMETIC_GLSL

#include "renderPark/stochasticRaytracingTables.glsl"

// The vector arithmetic of the path tracers of rpkBase on the device
// (stochasticRaytracing.comp, bidirectionalPathTracing.comp), in the order of
// operations of Vector3Dd, and the faces a leaving ray excludes

real epsilon()
{
    return shadingNumbers[PATH_EPSILON];
}

real dot3(rvec3 a, rvec3 b)
{
    precise real result = a.x * b.x + a.y * b.y + a.z * b.z;
    return result;
}

real lengthSquared3(rvec3 a)
{
    precise real result = a.x * a.x + a.y * a.y + a.z * a.z;
    return result;
}

// Vector3Dd::multiplyByInverse
rvec3 multiplyByInverse(rvec3 a, real s)
{
    precise real factor = s < -epsilon() || s > epsilon() ? real(1.0) / s : real(1.0);
    precise rvec3 result = rvec3(factor * a.x, factor * a.y, factor * a.z);
    return result;
}

real power2(real samplesTimesDensity)
{
    precise real result = samplesTimesDensity * samplesTimesDensity;
    return result;
}

// A face and its twin, the faces a ray that leaves the face does not hit
ivec3 leavingExclusions(int face)
{
    return ivec3(face, face < 0 ? -1 : pathFaceInteger(face, PATH_FACE_TWIN), -1);
}

#endif
