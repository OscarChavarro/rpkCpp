#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"

/**
This is a hack to get fresnel factors for perfect specular reflection and refraction
*/


#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapSampler.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/material/BsdfComponentInfo.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

PhotonMapSampler::PhotonMapSampler() {
    m_photonMap = NULL;
}

/**
Returns true a component was chosen, false if absorbed
*/
bool
PhotonMapSampler::chooseComponent(
    int flags1,
    int flags2,
    const PhongBidirScattDistFunc *bsdf,
    RpkRayHit *hit,
    bool doRR,
    double *x,
    double *probabilityDensityFunction,
    bool *chose1,
    double epsilon)
{
    bool shadingPointOk = false;
    SurfaceShadingPoint shadingPoint = hit->shadingPoint(&shadingPointOk, epsilon);
    if ( !shadingPointOk ) {
        return false;
    }

    ColorRgb color(0.0, 0.0, 0.0);
    double power1;
    double power2;
    double totalPower;

    // Choose between flags1 or flags2 scattering
    if ( bsdf != NULL ) {
        color = bsdf->splitBsdfScatteredPower(shadingPoint, flags1);
    }
    power1 = (double)(color.average());

    color = ColorRgb(0.0, 0.0, 0.0);
    if ( bsdf != NULL ) {
        color = bsdf->splitBsdfScatteredPower(shadingPoint, flags2);
    }
    power2 = (double)(color.average());

    totalPower = power1 + power2;

    if ( totalPower < epsilon ) {
        // No significant scattering
        return false;
    }

    // Account for russian roulette
    if ( !doRR ) {
        power1 /= totalPower;
        power2 /= totalPower;
        totalPower = 1.0;
    }

    // Use x for scattering choice
    if ( *x < power1 ) {
        *chose1 = true;
        *probabilityDensityFunction = power1;
        *x = *x / power1;
    } else if ( *x < totalPower ) {
        *chose1 = false;
        *probabilityDensityFunction = power2;
        *x = (*x - power1) / power2;
    } else {
        // Absorbed
        return false;
    }

    return true;
}

bool
PhotonMapSampler::sample(
    Camera *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    Background *sceneBackground,
    SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double x2,
    double epsilon,
    bool doRR,
    int flags)
{
    const PhongBidirScattDistFunc *bsdf = thisNode->m_useBsdf;
    bool sChosen;
    double pdfChoice;
    int sFlagMask;

    const int sFLAGS = BsdfComponentInfo::BSDF_SPECULAR_COMPONENT;
    const int gdFLAGS = ScatteringComponent::REFLECTION_GLOSSY | ScatteringComponent::REFLECTION_DIFFUSE;

    // Choose between S or D|G scattering
    // Hack to get separate specular en fresnel ok...
    if ( flags == ScatteringComponent::REFLECTION_SPECULAR ) {
        // Specular transmission can result in reflection
        sFlagMask = sFLAGS;
    } else {
        sFlagMask = flags;
    }
    if ( !chooseComponent(
        ((int)(sFLAGS & sFlagMask)),
        ((int)(gdFLAGS & flags)),
        bsdf,
        &thisNode->m_hit,
        doRR,
        &x2,
        &pdfChoice,
        &sChosen,
        epsilon) ) {
        return false; // Absorbed
    }

    // Get a sampled direction
    bool ok;

    if ( sChosen ) {
        ok = fresnelSample(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x2, flags, epsilon);
    } else {
        flags = ((int)(gdFLAGS & flags));
        ok = gdSample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x1, x2, flags, epsilon);
    }

    if ( ok ) {
        // Adjust probabilityDensityFunction with s vs gd choice
        newNode->m_pdfFromPrev *= pdfChoice;

        // Component propagation
        newNode->m_accUsedComponents = ((int)(thisNode->m_accUsedComponents | thisNode->m_usedComponents));
    }

    return ok;
}

/** The Fresnel sampler works as follows:
1. Index of refractions are taken
2. Reflectance and Transmittance values are taken. Normally one of the two
   would be zero.
2b. Complex index of refraction, converted into geometric iof
3. Perfect reflected and refracted (if necessary) directions are computed
4. cosines and fresnel formulas are computed
5. reflection or refraction is chosen
6. fresnel reflection/refraction multiplied by appropriate scattering powers
7. node filled in.
*/
double
PhotonMapSampler::bsdfGeometricIOR(const PhongBidirScattDistFunc *bsdf, double epsilon) {
    if ( bsdf == NULL ) {
        return 1.0; // Vacuum
    }

    // Convert to geometric IOR if necessary
    const RefractionIndex nc = bsdf->indexOfRefraction();
    return nc.getNi() > epsilon ? nc.cmplxTGmtrcRfrctIndx() : nc.getNr();
}

bool
PhotonMapSampler::chooseFresnelDirection(
    SimpleRaytracingPathNode *thisNode,
    int flags,
    double x2,
    Vector3Dd *dir,
    double *pdfDir,
    ColorRgb *scatteringColor,
    bool *doCosInverse,
    double epsilon)
{
    // Index of refractions are taken
    const double nc_in = PhotonMapSampler::bsdfGeometricIOR(thisNode->m_inBsdf, epsilon);
    const double nc_out = PhotonMapSampler::bsdfGeometricIOR(thisNode->m_outBsdf, epsilon);

    // Reflectance and Transmittance values are taken. Normally one of the two
    // would be zero
    const PhongBidirScattDistFunc *bsdf = thisNode->m_useBsdf;
    bool shadingPointOk = false;
    SurfaceShadingPoint shadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
    if ( !shadingPointOk ) {
        return false;
    }
    ColorRgb reflectance(0.0, 0.0, 0.0);
    if ( bsdf != NULL ) {
        reflectance = bsdf->splitBsdfScatteredPower(shadingPoint, ScatteringComponent::SPECULAR);
    }

    ColorRgb transmittance(0.0, 0.0, 0.0);
    if ( bsdf != NULL ) {
        transmittance = bsdf->splitBsdfScatteredPower(shadingPoint, ScatteringComponent::SPECULAR);
    }

    bool reflective = (reflectance.average() > epsilon);
    bool trans = (transmittance.average() > epsilon);

    if ( reflective && trans ) {
        Logger::reportMessage("PhotonMapSampler", Logger::ERROR, "FresnelFactor", "Cannot deal with simultaneous reflective & transit materials");
        return false;
    }

    // Fresnel reflection factor is computed.
    double cosI;
    double cost;
    double F;  // Fresnel reflection. (Refraction = 1 - T)
    BOOLEAN tir; // total internal reflection
    Vector3Dd reflectedDir;
    Vector3Dd refractedDir;

    if ( reflective ) {
        if ( flags & ScatteringComponent::REFLECTION_SPECULAR ) {
            // Hack !?
            F = 1.0;
            reflectedDir = ScatteringFrame::idealReflection(thisNode->m_inDirT, thisNode->m_normal);
            cosI = thisNode->m_normal.dotProduct(thisNode->m_inDirF);
            if ( cosI < 0 ) {
                Logger::reportMessage("PhotonMapSampler", Logger::ERROR, "fresnelSample", "cosI < 0");
            }
        } else {
            F = 0;
        }
    } else {
        refractedDir = ScatteringFrame::idealRefraction(
            thisNode->m_inDirT, thisNode->m_normal, nc_in, nc_out, &tir);

        if ( !tir ) {
            reflectedDir = ScatteringFrame::idealReflection(thisNode->m_inDirT, thisNode->m_normal);
        }

        // 4. Cosines and fresnel formulas are computed
        cosI = thisNode->m_normal.dotProduct(thisNode->m_inDirF);

        if ( cosI < 0 ) {
            Logger::reportMessage("PhotonMapSampler", Logger::ERROR, "fresnelSample", "cosI < 0");
        }

        if ( !tir ) {
            cost = -thisNode->m_normal.dotProduct(refractedDir);

            if ( cost < 0 ) {
                Logger::reportMessage("PhotonMapSampler", Logger::ERROR, "fresnelSample", "cost < 0");
            }

            double rParallel;
            double rPerpendicular;
            double nt = nc_out;
            double ni = nc_in;


            rParallel = (nt * cosI - ni * cost) / (nt * cosI + ni * cost);
            rPerpendicular = (ni * cosI - nt * cost) / (ni * cosI + nt * cost);

            F = 0.5 * (rParallel * rParallel + rPerpendicular * rPerpendicular);
        } else {
            F = 0; // All in refracted dir, which == reflected dir
        }
    }

    double T = 1.0 - F;
    bool reflected;

    // Choose reflection or refraction
    double sum = 0.0;

    if ( flags & ScatteringComponent::TRANSMISSION_SPECULAR ) {
        sum += T;
    } else {
        T = 0;
    }

    if ( flags & ScatteringComponent::REFLECTION_SPECULAR ) {
        sum += F;
    } else {
        F = 0;
    }

    if ( sum < epsilon ) {
        return false;
    }

    if ( x2 < T / sum ) {
        reflected = false;
        *dir = refractedDir;
        *pdfDir = T / sum;
    } else {
        reflected = true;
        *dir = reflectedDir;
        *pdfDir = F / sum;
    }

    // Compute bsdf evaluation here and determine if we
    // still need to divide by the cosine to get 'real'
    // specular transmission
    if ( reflected ) {
        if ( reflective ) {
            *scatteringColor = ColorRgb(
                F * reflectance.getR(),
                F * reflectance.getG(),
                F * reflectance.getB());
            *doCosInverse = false;
        } else {
            *scatteringColor = ColorRgb(
                F * transmittance.getR(),
                F * transmittance.getG(),
                F * transmittance.getB());
            *doCosInverse = true;
        }
    } else {
        *scatteringColor = ColorRgb(
            T * transmittance.getR(),
            T * transmittance.getG(),
            T * transmittance.getB());
        *doCosInverse = true;
    }

    return true;
}

bool
PhotonMapSampler::fresnelSample(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    Background *sceneBackground,
    const SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x2,
    int flags,
    double epsilon)
{
    Vector3Dd dir;
    double pdfDir;
    bool doCosInverse;
    ColorRgb scatteringColor;

    if ( !PhotonMapSampler::chooseFresnelDirection(thisNode, flags, x2, &dir, &pdfDir,
                                 &scatteringColor, &doCosInverse, epsilon) ) {
        return false;
    }

    // Reflection Type, changes thisNode->m_rayType and newNode->m_inBsdf
    DetermineRayType(thisNode, newNode, &dir);

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->m_rayType = STOPS;
        return false;
    }

    // Fill in bsdf evaluation. This is just reflectance or transmittance
    // given by ChooseFresnelDirection, but may be divided by a cosine
    // -- No bsdf components yet here !!
    if ( doCosInverse ) {
        double cosB = Math::abs(newNode->m_hit.getNormal().dotProduct(newNode->m_inDirT));
        double inv = (cosB < -VSDK::EPSILON || cosB > VSDK::EPSILON) ? 1.0 / cosB : 1.0;
        thisNode->m_bsdfEval = ColorRgb(
            inv * scatteringColor.getR(),
            inv * scatteringColor.getG(),
            inv * scatteringColor.getB());
    } else {
        thisNode->m_bsdfEval = scatteringColor;
    }

    // Fill in probability for previous node
    if ( m_computeFromNextPdf && prevNode ) {
        Logger::reportMessage("PhotonMapSampler", Logger::WARNING, "FresnelSampler", "FromNextPdf not supported");
    }

    // Component propagation
    if ( thisNode->m_rayType == REFLECTS ) {
        thisNode->m_usedComponents = ScatteringComponent::REFLECTION_SPECULAR;
    } else {
        thisNode->m_usedComponents = ScatteringComponent::TRANSMISSION_SPECULAR;
    }

    return true; // Node filled in
}

bool
PhotonMapSampler::gdSample(
    Camera *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    Background *sceneBackground,
    SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double x2,
    int flags,
    double epsilon)
{
    bool ok;

    // Sample G|D and use m_photonMap for importance sampling if possible.
    if ( m_photonMap == NULL ) {
        // We can just use standard bsdf sampling
        ok = BsdfSampler::sample(
            camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x1, x2, epsilon, false, flags);
        thisNode->m_usedComponents = flags;
        return ok;
    }

    // -- Currently NEVER reached!

    // Choose G or D
    const PhongBidirScattDistFunc *bsdf = thisNode->m_useBsdf;
    bool dChosen;
    double pdfChoice;

    // Choose between D or G scattering
    if ( !chooseComponent(ScatteringComponent::REFLECTION_DIFFUSE & flags,
                          ScatteringComponent::REFLECTION_GLOSSY & flags,
                          bsdf,
                          &thisNode->m_hit,
                          false,
                          &x1,
                          &pdfChoice,
                          &dChosen,
                          epsilon) ) {
        return false;
    }

    // Importance sampling using photon map x_1 & x_2 get transformed

    CoordinateSystem coord;
    double glossy_exponent;

    if ( dChosen ) {
        // Equation [ARVO1995b](6) in CoordinateSystem::setFromZAxis builds the
        // local tangent basis used by the spherical importance map.
        coord.setFromZAxis(&thisNode->m_normal, epsilon);
        glossy_exponent = 1;
        flags = ScatteringComponent::REFLECTION_DIFFUSE;
    } else {
        flags = ScatteringComponent::REFLECTION_GLOSSY;

        Logger::reportMessage("PhotonMapSampler", Logger::ERROR, "PhotonMapSampler::gdSample", "Not done yet");
        return false;
    }

    double photonMapPdf = m_photonMap->sample(thisNode->m_hit.getPoint(), &x1, &x2, &coord, flags, epsilon, glossy_exponent);

    // Do real sampling
    ok = BsdfSampler::sample(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        prevNode,
        thisNode,
        newNode,
        x1,
        x2,
        epsilon,
        false,
        flags);

    // Adjust probabilityDensityFunction
    if ( ok ) {
        newNode->m_pdfFromPrev *= pdfChoice * photonMapPdf;
        thisNode->m_usedComponents = flags;
    }

    return ok;
}

#endif
