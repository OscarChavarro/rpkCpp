#ifndef RPK_PATH_ARITHMETIC_GLSL
#define RPK_PATH_ARITHMETIC_GLSL

#include "common/vectorArithmetic.glsl"
#include "renderPark/stochasticRaytracingTables.glsl"

// What the path tracers of rpkBase on the device (stochasticRaytracing.comp,
// bidirectionalPathTracing.comp) add to VITRAL's vectorArithmetic.glsl: their
// tolerance, and the faces a leaving ray excludes

real epsilon()
{
    return shadingNumbers[PATH_EPSILON];
}

rvec3 multiplyByInverse(rvec3 a, real s)
{
    return multiplyByInverse(a, s, epsilon());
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
