#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/SpecularSampler.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

bool
SpecularSampler::sample(
    const CameraRaySampler */*camera*/,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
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
    if ( thisNode->useBsdf != NULL ) {
        bool shadingPointOk = false;
        thisNode->hit.shadingPoint(&shadingPointOk, epsilon); // Only whether the shading normal is known matters
        if ( !shadingPointOk ) {
            return false;
        }
        reflectance = thisNode->useBsdf->scatteredPower(ScatteringComponent::reflectionComponents(flags), NULL);
    }
    ColorRgb transmittance(0.0, 0.0, 0.0);
    if ( thisNode->useBsdf != NULL ) {
        bool shadingPointOk = false;
        thisNode->hit.shadingPoint(&shadingPointOk, epsilon); // Only whether the shading normal is known matters
        if ( !shadingPointOk ) {
            return false;
        }
        transmittance = thisNode->useBsdf->scatteredPower(ScatteringComponent::transmissionComponents(flags), NULL);
    }

    double avgReflectance = (double)(reflectance.average());
    double avgTransmittance = (double)(transmittance.average());
    double avgScattering = avgReflectance + avgTransmittance;

    if ( avgScattering < epsilon ) {
        return false;
    }

    // Just using one of the random numbers for scatter mode choice
    if ( x1 * avgScattering < avgReflectance ) {
        // REFLECT
        reflect = true;
        pdfDir *= avgReflectance / avgScattering;

        dir = ScatteringFrame::idealReflection(thisNode->getInDirT(), thisNode->getNormal());
    } else {
        // REFRACT
        BOOLEAN dummyBoolean;

        reflect = false;
        pdfDir *= avgTransmittance / avgScattering;

        // A null medium is vacuum
        const double inIndex = thisNode->inBsdf == NULL ? 1.0 : thisNode->inBsdf->getRefractionIndex();
        const double outIndex = thisNode->outBsdf == NULL ? 1.0 : thisNode->outBsdf->getRefractionIndex();

        dir = ScatteringFrame::idealRefraction(
            thisNode->getInDirT(),
            thisNode->getNormal(),
            inIndex,
            outIndex,
            &dummyBoolean);

    }

    if ( pdfDir < epsilon ) {
        return false;
    }

    // Reflection Type, changes thisNode->rayType and newNode->inBsdf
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
        thisNode->setRayType(STOPS);
        return false;
    }

    // Fill in bsdf evaluation. This is just reflectance or transmittance
    // No components yet here !!
    if ( reflect ) {
        thisNode->setBsdfEval(reflectance);
    } else {
        thisNode->setBsdfEval(transmittance);
    }

    // Fill in probability for previous node, normally not yet used
    if ( computeFromNextPdf && prevNode ) {
        double cosI = thisNode->getNormal().dotProduct(thisNode->getInDirF());
        double pdfDirI;
        double pdfRR;

        // prevPdf : new->this->prev pdf evaluation
        // normal direction is handled by the evalPdf routine

        pdfRR = avgScattering;
        pdfDirI = pdfDir;

        prevNode->setRrPdfFromNext(pdfRR);
        prevNode->setPdfFromNext(thisNode->previousAreaDensity(pdfDirI, cosI));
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
