#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/SpecularSampler.h"

bool
SpecularSampler::sample(
    const CameraRaySampler */*camera*/,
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
    int flags)
{
    Vector3Dd dir;
    double pdfDir = 1.0;
    bool reflect;

    // Choose a scattering mode : reflection vs. refraction
    ColorRgb reflectance(0.0, 0.0, 0.0);
    if ( thisNode->m_useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return false;
        }
        reflectance = thisNode->m_useBsdf->splitBsdfScatteredPower(
                thisShadingPoint,
                ScatteringComponent::reflectionComponents(flags));
    }
    ColorRgb transmittance(0.0, 0.0, 0.0);
    if ( thisNode->m_useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return false;
        }
        transmittance = thisNode->m_useBsdf->splitBsdfScatteredPower(
                thisShadingPoint,
                ScatteringComponent::transmissionComponents(flags));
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

        dir = ScatteringFrame::idealReflection(thisNode->m_inDirT, thisNode->m_normal);
    } else {
        // REFRACT
        bool dummyBoolean;

        reflect = false;
        pdfDir *= avgTransmittance / avgScattering;

        // A null medium is vacuum
        const double inIndex = thisNode->m_inBsdf == nullptr ? 1.0 : thisNode->m_inBsdf->indexOfRefraction().getNr();
        const double outIndex = thisNode->m_outBsdf == nullptr ? 1.0 : thisNode->m_outBsdf->indexOfRefraction().getNr();

        dir = ScatteringFrame::idealRefraction(
            thisNode->m_inDirT,
            thisNode->m_normal,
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
    const CameraRaySampler */*camera*/,
    SimpleRaytracingPathNode */*thisNode*/,
    SimpleRaytracingPathNode */*newNode*/,
    double /*epsilon*/,
    int /*flags*/,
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
    int /*flags*/,
    double *probabilityDensityFunction,
    double *probabilityDensityFunctionRR,
    double /*epsilon*/)
{
    *probabilityDensityFunction = 0.0;
    *probabilityDensityFunctionRR = 0.0;

    return 0.0;
}

#endif
