#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

// C++ port note: file statics instead of an unnamed namespace, and the
// functions of scatteringArithmetic qualified (a class here)

// Scattered power below which nothing is sampled (RenderPark's EPSILON)
static const double NO_SCATTERING = 1e-6;

static double
averageOf(const ColorRgb &color) {
    return (double)((color.getR() + color.getG() + color.getB()) / 3.0);
}

const double PhongLobe::LOWEST_SPECULAR_EXPONENT = 250.0;

PhongLobe::PhongLobe(const ColorRgb &inDiffuse, const ColorRgb &inNonDiffuse, const double inExponent):
    diffuse(inDiffuse),
    nonDiffuse(inNonDiffuse),
    exponent(inExponent),
    averageDiffuse(averageOf(inDiffuse)),
    averageNonDiffuse(averageOf(inNonDiffuse))
{
}

PhongLobe::PhongLobe(const PhongLobe &other):
    diffuse(other.diffuse),
    nonDiffuse(other.nonDiffuse),
    exponent(other.exponent),
    averageDiffuse(other.averageDiffuse),
    averageNonDiffuse(other.averageNonDiffuse)
{
}

/** Average diffuse color when the diffuse component is requested, else 0 */
double
PhongLobe::sampledDiffuse(const int components) const {
    return (components & ScatteringComponent::DIFFUSE) ? averageDiffuse : 0.0;
}

/** Average non-diffuse color when its component (glossy or specular) is requested, else 0 */
double
PhongLobe::sampledNonDiffuse(const int components) const {
    const int nonDiffuseComponent = isSpecular() ? ScatteringComponent::SPECULAR : ScatteringComponent::GLOSSY;
    return (components & nonDiffuseComponent) ? averageNonDiffuse : 0.0;
}

ColorRgb
PhongLobe::integrated(const int components) const {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;

    if ( components & ScatteringComponent::DIFFUSE ) {
        r += diffuse.getR();
        g += diffuse.getG();
        b += diffuse.getB();
    }

    const int nonDiffuseComponent = isSpecular() ? ScatteringComponent::SPECULAR : ScatteringComponent::GLOSSY;
    if ( components & nonDiffuseComponent ) {
        r += nonDiffuse.getR();
        g += nonDiffuse.getG();
        b += nonDiffuse.getB();
    }

    return ColorRgb(r, g, b);
}

ColorRgb
PhongLobe::reflectionEvaluate(const Vector3Dd &in, const Vector3Dd &out, const Vector3Dd &normal, const int components) const {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    const Vector3Dd inReversed = scatteringArithmetic::scale(-1.0, in);

    if ( scatteringArithmetic::dot(out, normal) < 0 ) {
        // Below the surface: transmission, not reflection
        return ColorRgb(0.0, 0.0, 0.0);
    }

    if ( (components & ScatteringComponent::DIFFUSE) && (averageDiffuse > 0.0) ) {
        r += M_1_PI * diffuse.getR();
        g += M_1_PI * diffuse.getG();
        b += M_1_PI * diffuse.getB();
    }

    const int nonDiffuseComponent = isSpecular() ? ScatteringComponent::SPECULAR : ScatteringComponent::GLOSSY;
    if ( (components & nonDiffuseComponent) && (averageNonDiffuse > 0.0) ) {
        const Vector3Dd idealReflected = ScatteringFrame::idealReflection(inReversed, normal);
        const double cosAlpha = scatteringArithmetic::dot(idealReflected, out);
        if ( cosAlpha > 0 ) {
            double factor = Math::pow(cosAlpha, exponent); // cos(a)^Ns
            factor *= (exponent + 2.0) / (2.0 * (double)M_PI); // Ks -> ks
            r += factor * nonDiffuse.getR();
            g += factor * nonDiffuse.getG();
            b += factor * nonDiffuse.getB();
        }
    }
    return ColorRgb(r, g, b);
}

Vector3Dd
PhongLobe::reflectionSample(
    const Vector3Dd &in,
    const Vector3Dd &normal,
    const BOOLEAN russianRoulette,
    const int components,
    double x1,
    const double x2,
    double *densityRef) const
{
    const Vector3Dd inReversed = scatteringArithmetic::scale(-1.0, in);
    *densityRef = 0;

    const double localDiffuse = sampledDiffuse(components);
    const double localNonDiffuse = sampledNonDiffuse(components);
    const double scatteredPower = localDiffuse + localNonDiffuse;
    if ( scatteredPower < NO_SCATTERING ) {
        return Vector3Dd(0.0, 0.0, 0.0);
    }

    if ( russianRoulette ) {
        if ( x1 > scatteredPower ) {
            // Absorption
            return Vector3Dd(0.0, 0.0, 0.0);
        }
        x1 /= scatteredPower;
    }

    const Vector3Dd idealDirection = ScatteringFrame::idealReflection(inReversed, normal);
    // The first variate chooses the part, then is rescaled into [0, 1) within it
    const BOOLEAN diffusePart = x1 < (localDiffuse / scatteredPower);
    const double xPart = diffusePart
        ? x1 / (localDiffuse / scatteredPower)
        : (x1 - (localDiffuse / scatteredPower)) / (localNonDiffuse / scatteredPower);
    double diffuseDensity = 0.0;
    double nonDiffuseDensity = 0.0;
    // Diffuse part cosine distributed around the normal; glossy or specular
    // part cos^Ns distributed around the mirror direction
    const Vector3Dd newDirection = diffusePart
        ? ScatteringFrame(normal).sampleCosine(xPart, x2, &diffuseDensity)
        : ScatteringFrame(idealDirection).samplePhong(exponent, xPart, x2, &nonDiffuseDensity);

    if ( diffusePart ) {
        const double cosAlpha = scatteringArithmetic::dot(idealDirection, newDirection);
        if ( cosAlpha > 0 ) {
            nonDiffuseDensity = (exponent + 1.0) * Math::pow(cosAlpha, exponent) / (2.0 * M_PI);
        }
    } else {
        const double cosTheta = scatteringArithmetic::dot(normal, newDirection);
        if ( cosTheta <= 0 ) {
            return newDirection;
        }
        diffuseDensity = cosTheta / M_PI;
    }

    *densityRef = localDiffuse * diffuseDensity + localNonDiffuse * nonDiffuseDensity;
    if ( !russianRoulette ) {
        *densityRef /= scatteredPower;
    }
    return newDirection;
}

void
PhongLobe::reflectionDensity(
    const Vector3Dd &in,
    const Vector3Dd &out,
    const Vector3Dd &normal,
    const int components,
    double *densityRef,
    double *survivalRef) const
{
    const Vector3Dd inReversed = scatteringArithmetic::scale(-1.0, in);
    *densityRef = 0;
    *survivalRef = 0;

    // The normal on the side of 'in'
    const double cosIn = scatteringArithmetic::dot(in, normal);
    const Vector3Dd goodNormal = cosIn >= 0 ? normal : scatteringArithmetic::scale(-1.0, normal);
    const double cosTheta = scatteringArithmetic::dot(goodNormal, out);
    if ( cosTheta < 0 ) {
        return;
    }

    const double localDiffuse = sampledDiffuse(components);
    const double localNonDiffuse = sampledNonDiffuse(components);
    const double scatteredPower = localDiffuse + localNonDiffuse;
    if ( scatteredPower < NO_SCATTERING ) {
        return;
    }

    double diffuseDensity = 0.0;
    if ( averageDiffuse > 0 ) {
        diffuseDensity = cosTheta / M_PI;
    }

    double nonDiffuseDensity = 0.0;
    if ( averageNonDiffuse > 0 ) {
        const Vector3Dd idealDirection = ScatteringFrame::idealReflection(inReversed, goodNormal);
        const double cosAlpha = scatteringArithmetic::dot(idealDirection, out);
        if ( cosAlpha > 0 ) {
            nonDiffuseDensity = (exponent + 1.0) * Math::pow(cosAlpha, (double)exponent) / (2.0 * M_PI);
        }
    }

    // RenderPark weighs both parts by their averages here, requested or not
    *densityRef = (averageDiffuse * diffuseDensity + averageNonDiffuse * nonDiffuseDensity) / scatteredPower;
    *survivalRef = scatteredPower;
}

ColorRgb
PhongLobe::transmissionEvaluate(
    const double inIndex,
    const double outIndex,
    const Vector3Dd &in,
    const Vector3Dd &out,
    const Vector3Dd &normal,
    const int components) const
{
    const Vector3Dd inReversed = scatteringArithmetic::scale(-1.0, in);
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;

    if ( (components & ScatteringComponent::DIFFUSE) && (averageDiffuse > 0) ) {
        // Diffuse transmission always crosses the boundary
        const BOOLEAN isReflection = (scatteringArithmetic::dot(normal, out) >= 0);
        if ( !isReflection ) {
            r += M_1_PI * diffuse.getR();
            g += M_1_PI * diffuse.getG();
            b += M_1_PI * diffuse.getB();
        }
    }

    const int nonDiffuseComponent = isSpecular() ? ScatteringComponent::SPECULAR : ScatteringComponent::GLOSSY;
    if ( (components & nonDiffuseComponent) && (averageNonDiffuse > 0) ) {
        BOOLEAN totalInternalReflection;
        const Vector3Dd idealRefracted = ScatteringFrame::idealRefraction(
            inReversed, normal, inIndex, outIndex, &totalInternalReflection);
        const double cosAlpha = scatteringArithmetic::dot(idealRefracted, out);
        if ( cosAlpha > 0 ) {
            double factor = Math::pow(cosAlpha, exponent); // cos(a)^Ns
            factor *= (exponent + 2.0) / (2.0 * (double)M_PI); // Ks -> ks
            r += factor * nonDiffuse.getR();
            g += factor * nonDiffuse.getG();
            b += factor * nonDiffuse.getB();
        }
    }
    return ColorRgb(r, g, b);
}

Vector3Dd
PhongLobe::transmissionSample(
    const double inIndex,
    const double outIndex,
    const Vector3Dd &in,
    const Vector3Dd &normal,
    const BOOLEAN russianRoulette,
    const int components,
    double x1,
    const double x2,
    double *densityRef) const
{
    const Vector3Dd inReversed = scatteringArithmetic::scale(-1.0, in);
    *densityRef = 0;

    const double localDiffuse = sampledDiffuse(components);
    const double localNonDiffuse = sampledNonDiffuse(components);
    const double scatteredPower = localDiffuse + localNonDiffuse;
    if ( scatteredPower < NO_SCATTERING ) {
        return Vector3Dd(0.0, 0.0, 0.0);
    }

    if ( russianRoulette ) {
        if ( x1 > scatteredPower ) {
            // Absorption
            return Vector3Dd(0.0, 0.0, 0.0);
        }
        x1 /= scatteredPower;
    }

    BOOLEAN totalInternalReflection;
    const Vector3Dd idealDirection = ScatteringFrame::idealRefraction(
        inReversed, normal, inIndex, outIndex, &totalInternalReflection);
    const Vector3Dd inverseNormal = scatteringArithmetic::scale(-1.0, normal);
    // The first variate chooses the part, then is rescaled into [0, 1) within it
    const BOOLEAN diffusePart = x1 < (localDiffuse / scatteredPower);
    const double xPart = diffusePart
        ? x1 / (localDiffuse / scatteredPower)
        : (x1 - (localDiffuse / scatteredPower)) / (localNonDiffuse / scatteredPower);
    double diffuseDensity = 0.0;
    double nonDiffuseDensity = 0.0;
    // Diffuse part cosine distributed in the transmitted hemisphere; glossy
    // or specular part cos^Ns distributed around the refracted direction
    const Vector3Dd newDirection = diffusePart
        ? ScatteringFrame(inverseNormal).sampleCosine(xPart, x2, &diffuseDensity)
        : ScatteringFrame(idealDirection).samplePhong(exponent, xPart, x2, &nonDiffuseDensity);

    if ( diffusePart ) {
        const double cosAlpha = scatteringArithmetic::dot(idealDirection, newDirection);
        if ( cosAlpha > 0 ) {
            nonDiffuseDensity = (exponent + 1.0) * Math::pow(cosAlpha, exponent) / (2.0 * M_PI);
        }
    } else {
        // A direction on the side of the normal is taken as total internal reflection
        const double cosTheta = scatteringArithmetic::dot(normal, newDirection);
        if ( cosTheta > 0 ) {
            diffuseDensity = cosTheta / M_PI;
        }
    }

    *densityRef = localDiffuse * diffuseDensity + localNonDiffuse * nonDiffuseDensity;
    if ( !russianRoulette ) {
        *densityRef /= scatteredPower;
    }
    return newDirection;
}

void
PhongLobe::transmissionDensity(
    const double inIndex,
    const double outIndex,
    const Vector3Dd &in,
    const Vector3Dd &out,
    const Vector3Dd &normal,
    const int components,
    double *densityRef,
    double *survivalRef) const
{
    const Vector3Dd inReversed = scatteringArithmetic::scale(-1.0, in);
    *densityRef = 0;
    *survivalRef = 0;

    // The normal on the side of 'in'
    const double cosIn = scatteringArithmetic::dot(in, normal);
    const Vector3Dd goodNormal = cosIn >= 0 ? normal : scatteringArithmetic::scale(-1.0, normal);
    const double cosTheta = scatteringArithmetic::dot(goodNormal, out);

    // Diffuse transmission only for a direction that crossed the surface
    const double localDiffuse = ((components & ScatteringComponent::DIFFUSE) && (cosTheta < 0)) ? averageDiffuse : 0.0;
    const double localNonDiffuse = sampledNonDiffuse(components);
    const double scatteredPower = localDiffuse + localNonDiffuse;
    if ( scatteredPower < NO_SCATTERING ) {
        return;
    }

    double diffuseDensity;
    if ( localDiffuse > 0 ) {
        diffuseDensity = cosTheta / M_PI;
    } else {
        diffuseDensity = 0.0;
    }

    double nonDiffuseDensity = 0.0;
    if ( localNonDiffuse > 0 ) {
        BOOLEAN totalInternalReflection;
        // With the normal turned around, the two sides swap
        const Vector3Dd idealDirection = cosIn >= 0
            ? ScatteringFrame::idealRefraction(inReversed, goodNormal, inIndex, outIndex, &totalInternalReflection)
            : ScatteringFrame::idealRefraction(inReversed, goodNormal, outIndex, inIndex, &totalInternalReflection);
        const double cosAlpha = scatteringArithmetic::dot(idealDirection, out);
        if ( cosAlpha > 0 ) {
            nonDiffuseDensity = (exponent + 1.0) * Math::pow(cosAlpha, (double)exponent) / (2.0 * M_PI);
        }
    }

    *densityRef = (localDiffuse * diffuseDensity + localNonDiffuse * nonDiffuseDensity) / scatteredPower;
    *survivalRef = scatteredPower;
}
