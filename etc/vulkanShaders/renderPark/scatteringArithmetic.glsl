#ifndef RPK_SCATTERING_ARITHMETIC_GLSL
#define RPK_SCATTERING_ARITHMETIC_GLSL

#include "common/real.glsl"

// The vector arithmetic of the scattering models of VITRAL
// (environment/material: scatteringArithmetic and ScatteringFrame), with the
// same operations in the same order

const real SCATTERING_NORMALIZATION_EPSILON = real(1.0e-6LF);
const real ONE_OVER_PI = real(0.318309886183790671537767526745028724LF);

// scatteringArithmetic::normalize of VITRAL
rvec3 scatteringNormalize(rvec3 v)
{
    precise real n = sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    precise real factor = n < -SCATTERING_NORMALIZATION_EPSILON || n > SCATTERING_NORMALIZATION_EPSILON
        ? real(1.0) / n : real(1.0);
    return rvec3(factor * v.x, factor * v.y, factor * v.z);
}

real scatteringDot(rvec3 a, rvec3 b)
{
    precise real result = a.x * b.x + a.y * b.y + a.z * b.z;
    return result;
}

// ScatteringFrame::idealReflection
rvec3 idealReflection(rvec3 incoming, rvec3 normal)
{
    precise real twice = real(2.0) * scatteringDot(normal, incoming);
    precise rvec3 reflected = rvec3(incoming.x - twice * normal.x, incoming.y - twice * normal.y,
        incoming.z - twice * normal.z);
    return scatteringNormalize(reflected);
}

// ScatteringFrame::idealRefraction
rvec3 idealRefraction(rvec3 incoming, rvec3 normal, real inIndex, real outIndex)
{
    precise real ratio = inIndex / outIndex;
    precise real cosIncident = -scatteringDot(incoming, normal);
    precise real cosTransmitted2 = real(1.0) + ratio * ratio * (cosIncident * cosIncident - real(1.0));
    if ( cosTransmitted2 < real(0.0) ) {
        return idealReflection(incoming, normal);
    }
    precise real normalScale = ratio * cosIncident - sqrt(cosTransmitted2);
    precise rvec3 refracted = rvec3(ratio * incoming.x + normalScale * normal.x,
        ratio * incoming.y + normalScale * normal.y, ratio * incoming.z + normalScale * normal.z);
    return scatteringNormalize(refracted);
}

#endif
