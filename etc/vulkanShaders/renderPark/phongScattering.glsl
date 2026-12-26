#ifndef RPK_PHONG_SCATTERING_GLSL
#define RPK_PHONG_SCATTERING_GLSL

#include "renderPark/scatteringArithmetic.glsl"
#include "renderPark/shadingTables.glsl"

// VITRAL's PhongMaterial and PhongLobe (environment/material) for all the
// scattering components (ScatteringComponent::SCATTERING_ALL, as the
// stochastic raytracer asks), with the same operations in the same order: a
// material of the tables of the device has no texture and no transmission
// (the host refuses others), and the light leaves it into the medium it came
// from. The transcendental functions are those of real.glsl.

// A material: emission present, its radiance (PhongMaterial::emissionEvaluate:
// emittance / pi), reflection lobe present, its diffuse color and average,
// its non-diffuse color and average, its exponent, then the reflection part
// of PhongMaterial::samplingProbabilities (the average of the integrated
// reflectance)
const int PHONG_EMISSION = 0;
const int PHONG_EMITTED_RADIANCE = 1;
const int PHONG_REFLECTION = 4;
const int PHONG_DIFFUSE = 5;
const int PHONG_DIFFUSE_AVERAGE = 8;
const int PHONG_NON_DIFFUSE = 9;
const int PHONG_NON_DIFFUSE_AVERAGE = 12;
const int PHONG_EXPONENT = 13;
const int PHONG_REFLECTION_PART = 14;
const int PHONG_NUMBERS = 15;

// PhongMaterial::NO_SCATTERING and PhongLobe::NO_SCATTERING
const real PHONG_NO_SCATTERING = real(1.0e-6LF);
// ScatteringFrame::DEGENERATE_AXIS
const real PHONG_DEGENERATE_AXIS = real(1.0e-6LF);

// scatteringArithmetic::combine: a v + b w
rvec3 phongCombine(real a, rvec3 v, real b, rvec3 w)
{
    precise rvec3 result = rvec3(a * v.x + b * w.x, a * v.y + b * w.y, a * v.z + b * w.z);
    return result;
}

// The X and Y axes of ScatteringFrame(unitZ)
void phongFrame(rvec3 z, out rvec3 x, out rvec3 y)
{
    precise real zz = sqrt(real(1.0) - z.z * z.z);
    if ( zz < PHONG_DEGENERATE_AXIS ) {
        x = rvec3(real(1.0), real(0.0), real(0.0));
    } else {
        precise real xx = z.y / zz;
        precise real xy = -z.x / zz;
        x = rvec3(xx, xy, real(0.0));
    }
    precise rvec3 completing = rvec3(z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x);
    y = completing;
}

// ScatteringFrame::sampleCosine
rvec3 phongSampleCosine(rvec3 z, real xi1, real xi2, out real density)
{
    rvec3 x;
    rvec3 y;
    phongFrame(z, x, y);
    precise real phi = real(2.0) * REAL_PI * xi1;
    real cosPhi = rcos(phi);
    real sinPhi = rsin(phi);
    precise real cosTheta = sqrt(real(1.0) - xi2);
    precise real sinTheta = sqrt(xi2);
    rvec3 planar = phongCombine(cosPhi, x, sinPhi, y);
    precise real cosineDensity = cosTheta / REAL_PI;
    density = cosineDensity;
    return phongCombine(sinTheta, planar, cosTheta, z);
}

// ScatteringFrame::samplePhong
rvec3 phongSampleLobe(rvec3 z, real n, real xi1, real xi2, out real density)
{
    rvec3 x;
    rvec3 y;
    phongFrame(z, x, y);
    precise real phi = real(2.0) * REAL_PI * xi1;
    real cosPhi = rcos(phi);
    real sinPhi = rsin(phi);
    precise real power = real(1.0) / (n + real(1.0));
    real cosTheta = rpow(xi2, power);
    precise real sinTheta = sqrt(real(1.0) - cosTheta * cosTheta);
    rvec3 planar = phongCombine(cosPhi, x, sinPhi, y);
    precise real lobeDensity = (n + real(1.0)) * rpow(cosTheta, n) / (real(2.0) * REAL_PI);
    density = lobeDensity;
    return phongCombine(sinTheta, planar, cosTheta, z);
}

// (exponent + 1) cos^exponent / 2 pi, the density of the Phong lobe
real phongLobeDensity(int material, real cosAlpha)
{
    real exponent = shadingNumbers[material + PHONG_EXPONENT];
    precise real density = (exponent + real(1.0)) * rpow(cosAlpha, exponent) / (real(2.0) * REAL_PI);
    return density;
}

// PhongLobe::reflectionSample, without Russian roulette
rvec3 phongReflectionSample(int material, rvec3 incoming, rvec3 normal, real x1, real x2, out real density)
{
    rvec3 inReversed = -incoming;
    density = real(0.0);
    real localDiffuse = shadingNumbers[material + PHONG_DIFFUSE_AVERAGE];
    real localNonDiffuse = shadingNumbers[material + PHONG_NON_DIFFUSE_AVERAGE];
    precise real scatteredPower = localDiffuse + localNonDiffuse;
    if ( scatteredPower < PHONG_NO_SCATTERING ) {
        return rvec3(real(0.0));
    }
    rvec3 idealDirection = idealReflection(inReversed, normal);
    precise real diffuseShare = localDiffuse / scatteredPower;
    bool diffusePart = x1 < diffuseShare;
    precise real nonDiffuseShare = localNonDiffuse / scatteredPower;
    precise real xPart = diffusePart ? x1 / diffuseShare : (x1 - diffuseShare) / nonDiffuseShare;
    real diffuseDensity = real(0.0);
    real nonDiffuseDensity = real(0.0);
    rvec3 newDirection;
    if ( diffusePart ) {
        newDirection = phongSampleCosine(normal, xPart, x2, diffuseDensity);
        real cosAlpha = scatteringDot(idealDirection, newDirection);
        if ( cosAlpha > real(0.0) ) {
            nonDiffuseDensity = phongLobeDensity(material, cosAlpha);
        }
    } else {
        newDirection = phongSampleLobe(idealDirection, shadingNumbers[material + PHONG_EXPONENT], xPart, x2,
            nonDiffuseDensity);
        real cosTheta = scatteringDot(normal, newDirection);
        if ( cosTheta <= real(0.0) ) {
            return newDirection;
        }
        precise real cosineDensity = cosTheta / REAL_PI;
        diffuseDensity = cosineDensity;
    }
    precise real sum = localDiffuse * diffuseDensity + localNonDiffuse * nonDiffuseDensity;
    sum /= scatteredPower;
    density = sum;
    return newDirection;
}

// PhongLobe::reflectionDensity
real phongReflectionDensity(int material, rvec3 incoming, rvec3 outgoing, rvec3 normal)
{
    rvec3 inReversed = -incoming;
    real cosIn = scatteringDot(incoming, normal);
    rvec3 goodNormal = cosIn >= real(0.0) ? normal : -normal;
    real cosTheta = scatteringDot(goodNormal, outgoing);
    if ( cosTheta < real(0.0) ) {
        return real(0.0);
    }
    real averageDiffuse = shadingNumbers[material + PHONG_DIFFUSE_AVERAGE];
    real averageNonDiffuse = shadingNumbers[material + PHONG_NON_DIFFUSE_AVERAGE];
    precise real scatteredPower = averageDiffuse + averageNonDiffuse;
    if ( scatteredPower < PHONG_NO_SCATTERING ) {
        return real(0.0);
    }
    precise real diffuseDensity = real(0.0);
    if ( averageDiffuse > real(0.0) ) {
        diffuseDensity = cosTheta / REAL_PI;
    }
    real nonDiffuseDensity = real(0.0);
    if ( averageNonDiffuse > real(0.0) ) {
        rvec3 idealDirection = idealReflection(inReversed, goodNormal);
        real cosAlpha = scatteringDot(idealDirection, outgoing);
        if ( cosAlpha > real(0.0) ) {
            nonDiffuseDensity = phongLobeDensity(material, cosAlpha);
        }
    }
    precise real density = (averageDiffuse * diffuseDensity + averageNonDiffuse * nonDiffuseDensity) / scatteredPower;
    return density;
}

// The texture part, reflection part and transmission part of
// PhongMaterial::samplingProbabilities: no texture and no transmission
real phongReflectionPart(int material)
{
    return shadingNumbers[material + PHONG_REFLECTION] != real(0.0)
        ? shadingNumbers[material + PHONG_REFLECTION_PART] : real(0.0);
}

// PhongMaterial::scatteringSample
rvec3 phongScatteringSample(int material, rvec3 normal, rvec3 incoming, bool russianRoulette, real x1, real x2,
    out real density)
{
    density = real(0.0);
    precise real texturePart = real(0.0);
    precise real reflectionPart = phongReflectionPart(material);
    precise real transmissionPart = real(0.0);
    precise real scattering = texturePart + reflectionPart + transmissionPart;
    if ( scattering < PHONG_NO_SCATTERING ) {
        return rvec3(real(0.0));
    }
    if ( !russianRoulette ) {
        texturePart /= scattering;
        reflectionPart /= scattering;
        transmissionPart /= scattering;
    }
    // x1 < texturePart cannot be: the texture part is 0
    precise real x = x1 - texturePart;
    if ( !(x < reflectionPart) ) {
        // Absorption (x - reflectionPart < transmissionPart cannot be either)
        return rvec3(real(0.0));
    }
    x /= reflectionPart;
    real p;
    rvec3 outgoing = phongReflectionSample(material, incoming, normal, x, x2, p);
    if ( p < PHONG_NO_SCATTERING ) {
        return outgoing;
    }
    precise real sum = reflectionPart * p;
    precise real textureDensity = scatteringDot(normal, outgoing) / REAL_PI;
    sum += texturePart * textureDensity;
    sum += transmissionPart * real(0.0);
    density = sum;
    return outgoing;
}

// PhongMaterial::scatteringDensity: the density, and the survival
// probability (pdfRR) in `survival`
real phongScatteringDensity(int material, rvec3 normal, rvec3 incoming, rvec3 outgoing, out real survival)
{
    survival = real(0.0);
    precise real texturePart = real(0.0);
    precise real reflectionPart = phongReflectionPart(material);
    precise real transmissionPart = real(0.0);
    precise real scattering = texturePart + reflectionPart + transmissionPart;
    if ( scattering < PHONG_NO_SCATTERING ) {
        return real(0.0);
    }
    survival = scattering;
    precise real textureDensity = scatteringDot(normal, outgoing) / REAL_PI;
    precise real density = texturePart * textureDensity;
    real p = shadingNumbers[material + PHONG_REFLECTION] != real(0.0)
        ? phongReflectionDensity(material, incoming, outgoing, normal) : real(0.0);
    density += reflectionPart * p;
    density += transmissionPart * real(0.0);
    density /= scattering;
    return density;
}

// PhongMaterial::scatteringEvaluate (PhongLobe::reflectionEvaluate)
rvec3 phongScatteringEvaluate(int material, rvec3 normal, rvec3 incoming, rvec3 outgoing)
{
    precise rvec3 value = rvec3(real(0.0));
    if ( shadingNumbers[material + PHONG_REFLECTION] == real(0.0) ) {
        return value;
    }
    rvec3 inReversed = -incoming;
    precise rvec3 reflected = rvec3(real(0.0));
    if ( !(scatteringDot(outgoing, normal) < real(0.0)) ) {
        if ( shadingNumbers[material + PHONG_DIFFUSE_AVERAGE] > real(0.0) ) {
            reflected += ONE_OVER_PI * readNumbers3Shading(material + PHONG_DIFFUSE);
        }
        if ( shadingNumbers[material + PHONG_NON_DIFFUSE_AVERAGE] > real(0.0) ) {
            rvec3 idealReflected = idealReflection(inReversed, normal);
            real cosAlpha = scatteringDot(idealReflected, outgoing);
            if ( cosAlpha > real(0.0) ) {
                real exponent = shadingNumbers[material + PHONG_EXPONENT];
                precise real factor = rpow(cosAlpha, exponent);
                factor *= (exponent + real(2.0)) / (real(2.0) * REAL_PI);
                reflected += factor * readNumbers3Shading(material + PHONG_NON_DIFFUSE);
            }
        }
    }
    value += reflected;
    value += rvec3(real(0.0));
    return value;
}

// PhongMaterial::emissionEvaluate with the diffuse component
rvec3 phongEmissionEvaluate(int material, rvec3 normal, rvec3 outgoing)
{
    real cosL = scatteringDot(outgoing, normal);
    if ( cosL < real(0.0) || shadingNumbers[material + PHONG_EMISSION] == real(0.0) ) {
        return rvec3(real(0.0));
    }
    return readNumbers3Shading(material + PHONG_EMITTED_RADIANCE);
}

#endif
