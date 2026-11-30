#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/material/PhongBidirectionalReflectanceDistributionFunction.h"
#include "vsdk/toolkit/material/PhongEmittanceDistributionFunction.h"
#include "vsdk/toolkit/material/Xxdf.h"

static ColorRgb
black() {
    return ColorRgb(0.0, 0.0, 0.0);
}

static bool
isBlack(const ColorRgb &c) {
    return Math::abs(c.getR()) < VSDK::EPSILON
        && Math::abs(c.getG()) < VSDK::EPSILON
        && Math::abs(c.getB()) < VSDK::EPSILON;
}

static ColorRgb
addColor(const ColorRgb &a, const ColorRgb &b) {
    return ColorRgb(a.getR() + b.getR(), a.getG() + b.getG(), a.getB() + b.getB());
}

static ColorRgb
scaleColor(double scale, const ColorRgb &c) {
    return ColorRgb(scale * c.getR(), scale * c.getG(), scale * c.getB());
}

bool
PhongEmitDistFunc::isSpecular() const {
    return Ns >= PHONG_LOWEST_SPECULAR_EXP;
}

/**
Creates Phong type EDF, BRDF, BTDF data structs:
Kd = diffuse emittance [W/m^2], reflectance or transmittance (number between 0 and 1)
Ks = specular emittance, reflectance or transmittance (same dimensions as Kd)
Ns = Phong exponent.
note: Emittance is total power emitted by the light source per unit of area
*/
PhongEmitDistFunc::PhongEmitDistFunc(
    const ColorRgb *KdParameter,
    const ColorRgb *KsParameter,
    double NsParameter):
    Kd(*KdParameter),
    kd(scaleColor((1.00 / ((double)(M_PI))), *KdParameter)),
    Ks(*KsParameter),
    Ns(((double)(NsParameter)))
{
    if ( !isBlack(Ks) ) {
        Logger::reportMessage("PhongEmittanceDistributionFunction", Logger::WARNING, "phongEdfCreate", "Non-diffuse light sources not yet implemented");
    }
}

PhongEmitDistFunc::~PhongEmitDistFunc() {
}

/**
Returns emittance, reflectance, transmittance
*/
ColorRgb
PhongEmitDistFunc::phongEmittance(const ShadingContext * /*context*/, const char flags) const {
    ColorRgb result = black();
    if ( flags & DIFFUSE_COMPONENT ) {
        result = addColor(result, Kd);
    }

    if ( isSpecular() ) {
        if ( flags & SPECULAR_COMPONENT ) {
            result = addColor(result, Ks);
        }
    } else {
        if ( flags & GLOSSY_COMPONENT ) {
            result = addColor(result, Ks);
        }
    }

    return result;
}

/**
Returns the emittance (self-emitted radiant exitance) [W / m ^ 2] of the EDF
*/

bool
PhongEmitDistFunc::edfIsTextured() {
    return false;
}

/**
Evaluates the edf: return exitant radiance [W/m^2 sr] into the direction
out. If probabilityDensityFunction is not null, the stochasticJacobiProbability density of the direction is
computed and returned in probabilityDensityFunction
*/
ColorRgb
PhongEmitDistFunc::phongEdfEval(
    const ShadingContext *context,
    const Vector3Dd *out,
    char flags,
    double *probabilityDensityFunction) const
{
    Vector3Dd normal;
    ColorRgb result = black();
    double cosL;
    if ( probabilityDensityFunction ) {
        *probabilityDensityFunction = 0.0;
    }

    if ( context == NULL || !context->hasFlag(SHCTX_NORMAL) ) {
        Logger::reportMessage("PhongEmittanceDistributionFunction", Logger::WARNING, "phongEdfEval", "Couldn't determine shading normal");
        return result;
    }
    normal = context->getShadingNormal();

    cosL = out->dotProduct(normal);

    if ( cosL < 0.0 ) {
        return result;
    } // Back face of a light does not radiate

    // kd + ks (idealReflected * out) ^ n

    if ( flags & DIFFUSE_COMPONENT ) {
        // Divide by PI to turn radiant exitance [W / m ^ 2] into exitant radiance [W / m ^ 2 sr]
        result = addColor(result, kd);
        if ( probabilityDensityFunction ) {
            *probabilityDensityFunction = cosL / M_PI;
        }
    }

    if ( flags & SPECULAR_COMPONENT ) {
        // ???
    }

    return result;
}

/**
Samples a direction according to the specified edf and emission range determined
by flags. If emitted_radiance is not a null pointer, the emitted radiance along
the generated direction is returned. If probabilityDensityFunction is not null, the stochasticJacobiProbability density
of the generated direction is computed and returned in probabilityDensityFunction
*/
Vector3Dd
PhongEmitDistFunc::phongEdfSample(
    const ShadingContext *context,
    char flags,
    double xi1,
    double xi2,
    ColorRgb *selfEmittedRadiance,
    double *probabilityDensityFunction) const
{
    if ( selfEmittedRadiance ) {
        *selfEmittedRadiance = black();
    }
    if ( probabilityDensityFunction ) {
        *probabilityDensityFunction = 0.0;
    }

    Vector3Dd dir(0.0, 0.0, 1.0);
    if ( flags & DIFFUSE_COMPONENT ) {
        double sProbabilityDensityFunction;
        CoordinateSystem coord;

        if ( context == NULL || !context->hasFlag(SHCTX_NORMAL) ) {
            Logger::reportMessage("PhongEmittanceDistributionFunction", Logger::WARNING, "phongEdfEval", "Couldn't determine shading normal");
            return dir;
        }
        Vector3Dd normal = context->getShadingNormal();

        // Section [ARVO1995b].2: two independent samples (xi1, xi2) in [0,1]^2
        // are mapped to a direction on the hemisphere after building a local frame.
        coord.setFromZAxis(&normal, VSDK::EPSILON);
        dir = coord.sampleHemisphereCosTheta(xi1, xi2, &sProbabilityDensityFunction);
        if ( probabilityDensityFunction ) {
            *probabilityDensityFunction = sProbabilityDensityFunction;
        }
        if ( selfEmittedRadiance ) {
            *selfEmittedRadiance = scaleColor((1.0 / ((double)(M_PI))), Kd);
        }
    }

    return dir;
}

/**
Computes a shading frame at the given hit point. The Z axis of this frame is
the shading normal, The X axis is in the tangent plane on the surface at the
hit point ("brush" direction relevant for anisotropic shaders e.g.). Y
is perpendicular to X and Z. X and Y may be null pointers. In this case,
only the shading normal is returned, avoiding computation of the X and
Y axis if possible).
Note: also edf's can have a routine for computing the shading frame. If a
material has both an edf and a bsdf, the shading frame shall of course
be the same.
This routine returns TRUE if a shading frame could be constructed and FALSE if
not. In the latter case, a default frame needs to be used (not computed by this
routine - pointShadingFrame() in material.[ch] constructs such a frame if
needed)
*/
bool
PhongEmitDistFunc::edfShadingFrame(
    const ShadingContext & /*context*/,
    const Vector3Dd * /*X*/,
    const Vector3Dd * /*Y*/,
    const Vector3Dd * /*Z*/) {
    return false;
}
