#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/SpecularSampler.h"

bool
SpecularSampler::sample(
    Camera */*camera*/,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    Background *sceneBackground,
    SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double /*x2*/,
    double epsilon,
    bool /*doRR*/,
    char flags)
{
    Vector3Dd dir;
    double pdfDir = 1.0;
    bool reflect;

    // Choose a scattering mode : reflection vs. refraction
    ColorRgb reflectance(0.0, 0.0, 0.0);
    if ( thisNode->m_useBsdf != nullptr ) {
        bool shctxOk = false;
        ShadingContext thisContext = thisNode->m_hit.shadingContext(&shctxOk, epsilon);
        if ( !shctxOk ) {
            return false;
        }
        reflectance = thisNode->m_useBsdf->splitBsdfScatteredPower(
                thisContext,
                BsdfComponentFlag::getBrdfFlags(flags));
    }
    ColorRgb transmittance(0.0, 0.0, 0.0);
    if ( thisNode->m_useBsdf != nullptr ) {
        bool shctxOk = false;
        ShadingContext thisContext = thisNode->m_hit.shadingContext(&shctxOk, epsilon);
        if ( !shctxOk ) {
            return false;
        }
        transmittance = thisNode->m_useBsdf->splitBsdfScatteredPower(
                thisContext,
                BsdfComponentFlag::getBtdfFlags(flags));
    }

    double avgReflectance = static_cast<double>(reflectance.average());
    double avgTransmittance = static_cast<double>(transmittance.average());
    double avgScattering = avgReflectance + avgTransmittance;

    if ( avgScattering < epsilon ) {
        return false;
    }

    // Just using one of the random numbers for scatter mode choice
    if ( x1 * avgScattering < avgReflectance ) {
        // REFLECT
        reflect = true;
        pdfDir *= avgReflectance / avgScattering;

        dir = Xxdf::idealReflectedDirection(&thisNode->m_inDirT, &thisNode->m_normal);
    } else {
        // REFRACT
        bool dummyBoolean;
        RefractionIndex inIndex{};
        RefractionIndex outIndex{};

        reflect = false;
        pdfDir *= avgTransmittance / avgScattering;

        if ( thisNode->m_inBsdf == nullptr ) {
            inIndex.set(1.0, 0.0); // Vacuum
        } else {
            thisNode->m_inBsdf->indexOfRefraction(&inIndex);
        }

        if ( thisNode->m_outBsdf == nullptr ) {
            outIndex.set(1.0, 0.0); // Vacuum
        } else {
            thisNode->m_outBsdf->indexOfRefraction(&outIndex);
        }

        dir = Xxdf::idealRefractedDirection(
            &thisNode->m_inDirT,
            &thisNode->m_normal,
            inIndex,
            outIndex,
            &dummyBoolean);
    }

    if ( pdfDir < epsilon ) {
        return false;
    }

    // Reflection Type, changes thisNode->m_rayType and newNode->m_inBsdf
    DetermineRayType(thisNode, newNode, &dir);

    // Transfer
    if ( !sampleTransfer(
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            thisNode,
            newNode,
            &dir,
            pdfDir,
            epsilon) ) {
        thisNode->m_rayType = PathRayType::STOPS;
        return false;
    }

    // Fill in bsdf evaluation. This is just reflectance or transmittance
    // No components yet here !!
    if ( reflect ) {
        thisNode->m_bsdfEval = reflectance;
    } else {
        thisNode->m_bsdfEval = transmittance;
    }

    // Fill in probability for previous node, normally not yet used
    if ( m_computeFromNextPdf && prevNode ) {
        double cosI = thisNode->m_normal.dotProduct(thisNode->m_inDirF);
        double pdfDirI;
        double pdfRR;

        // prevPdf : new->this->prev pdf evaluation
        // normal direction is handled by the evalPdf routine

        pdfRR = avgScattering;
        pdfDirI = pdfDir;

        prevNode->m_rrPdfFromNext = pdfRR;
        prevNode->m_pdfFromNext = pdfDirI * thisNode->m_G / cosI;
    }

    return true; // Node filled in
}

double
SpecularSampler::evalPDF(
    Camera */*camera*/,
    SimpleRaytracingPathNode */*thisNode*/,
    SimpleRaytracingPathNode */*newNode*/,
    double /*epsilon*/,
    char /*flags*/,
    double *probabilityDensityFunction,
    double *probabilityDensityFunctionRR)
{
    if ( probabilityDensityFunction ) {
        *probabilityDensityFunction = 0;
    }
    if ( probabilityDensityFunctionRR ) {
        *probabilityDensityFunctionRR = 0;
    }

    return 0.0; // Specular reflection can only be done by sampling!
}


double
SpecularSampler::EvalPDFPrev(
    SimpleRaytracingPathNode */*prevNode*/,
    SimpleRaytracingPathNode */*thisNode*/,
    SimpleRaytracingPathNode */*newNode*/,
    char /*flags*/,
    double *probabilityDensityFunction,
    double *probabilityDensityFunctionRR,
    double /*epsilon*/)
{
    *probabilityDensityFunction = 0.0;
    *probabilityDensityFunctionRR = 0.0;

    return 0.0;
}

#endif
