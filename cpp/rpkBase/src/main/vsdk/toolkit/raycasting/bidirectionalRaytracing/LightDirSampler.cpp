#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightDirSampler.h"

/**
sample : newNode gets filled, others may change
*/
bool
LightDirSampler::sample(
    const CameraRaySampler */*camera*/,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode */*prevNode*/,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double x2,
    double epsilon,
    bool /*doRR*/,
    int /*flags*/)
{
    double pdfDir = 0.0;

    if ( thisNode->hit.getMaterial() == nullptr || !thisNode->hit.getMaterial()->hasEmission() ) {
        Logger::reportMessage("LightDirSampler", Logger::ERROR, "CLightDirSampler::sample", "No EDF");
        return false;
    }

    // Sample a light direction
    Vector3Dd dir(0.0, 0.0, 0.0);
    if ( thisNode->hit.getMaterial() != nullptr && thisNode->hit.getMaterial()->hasEmission() ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint lightShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return false;
        }
        ColorRgb emittedRadiance(0.0, 0.0, 0.0);
        dir = thisNode->hit.getMaterial()->emissionSample(&lightShadingPoint, ScatteringComponent::DIFFUSE, x1, x2, &emittedRadiance, &pdfDir);
        thisNode->setBsdfEval(emittedRadiance);
    }

    if ( pdfDir < epsilon ) {
        return false;
    } // Zero probabilityDensityFunction event, no valid sample

    // Determine ray type
    thisNode->setRayType(PathRayType::STARTS);
    newNode->inBsdf = thisNode->outBsdf; // Light can be placed in a medium

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->setRayType(PathRayType::STOPS);
        return false;
    }

    // Diffuse lights only, put this correctly in 'bsdfEval'
    thisNode->bsdfComp.Clear();
    thisNode->bsdfComp.Fill(thisNode->getBsdfEval(), ScatteringComponent::REFLECTION_DIFFUSE);

    // Component propagation
    thisNode->setUsedComponents(ScatteringComponent::NONE); // the light...
    newNode->setAccUsedComponents(thisNode->getAccUsedComponents() | thisNode->getUsedComponents());

    newNode->setAccumulatedRussianRouletteFactors(thisNode->getAccumulatedRussianRouletteFactors());

    return true;
}

double
LightDirSampler::evalPDF(
    const CameraRaySampler */*camera*/,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double epsilon,
    int /*flags*/,
    double * /*probabilityDensityFunction*/,
    double * /*probabilityDensityFunctionRR*/)
{
    double pdfDir;
    double cosA;
    double dist;
    double dist2;
    Vector3Dd outDir;

    if ( thisNode->hit.getMaterial() == nullptr || !thisNode->hit.getMaterial()->hasEmission() ) {
        Logger::reportMessage("LightDirSampler", Logger::ERROR, "CLightDirSampler::evalPdf", "No EDF");
        return false;
    }
    // More efficient with extra params?

    outDir = (newNode->hit.getPoint()).subtract(thisNode->hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = java::Math::sqrt(dist2);
    outDir = outDir.multiplyByInverse(static_cast<double>(dist), epsilon);

    // EDF sampling
    if ( thisNode->hit.getMaterial() == nullptr || !thisNode->hit.getMaterial()->hasEmission() ) {
        pdfDir = 0.0;
    } else {
        bool shadingPointOk = false;
        SurfaceShadingPoint lightShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return 0.0;
        }
        thisNode->hit.getMaterial()->emissionEvaluate(&lightShadingPoint, outDir, ScatteringComponent::DIFFUSE, &pdfDir);
    }

    if ( pdfDir < 0.0 ) {
        // Back face of a light does not radiate !
        return 0.0;
    }

    cosA = -outDir.dotProduct(newNode->getNormal());

    return PathVertex::areaDensity(pdfDir, cosA, dist2);
}

#endif
