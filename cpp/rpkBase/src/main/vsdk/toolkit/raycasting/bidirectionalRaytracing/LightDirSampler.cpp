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

    if ( thisNode->m_hit.getMaterial() == nullptr || !thisNode->m_hit.getMaterial()->hasEmission() ) {
        Logger::reportMessage("LightDirSampler", Logger::ERROR, "CLightDirSampler::sample", "No EDF");
        return false;
    }

    // Sample a light direction
    Vector3Dd dir(0.0, 0.0, 0.0);
    if ( thisNode->m_hit.getMaterial() != nullptr && thisNode->m_hit.getMaterial()->hasEmission() ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint lightShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return false;
        }
        ColorRgb emittedRadiance(0.0, 0.0, 0.0);
        dir = thisNode->m_hit.getMaterial()->emissionSample(&lightShadingPoint, ScatteringComponent::DIFFUSE, x1, x2, &emittedRadiance, &pdfDir);
        thisNode->m_bsdfEval = emittedRadiance;
    }

    if ( pdfDir < epsilon ) {
        return false;
    } // Zero probabilityDensityFunction event, no valid sample

    // Determine ray type
    thisNode->m_rayType = PathRayType::STARTS;
    newNode->m_inBsdf = thisNode->m_outBsdf; // Light can be placed in a medium

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->m_rayType = PathRayType::STOPS;
        return false;
    }

    // Diffuse lights only, put this correctly in 'bsdfEval'
    thisNode->m_bsdfComp.Clear();
    thisNode->m_bsdfComp.Fill(thisNode->m_bsdfEval, ScatteringComponent::REFLECTION_DIFFUSE);

    // Component propagation
    thisNode->m_usedComponents = ScatteringComponent::NONE; // the light...
    newNode->m_accUsedComponents = thisNode->m_accUsedComponents | thisNode->m_usedComponents;

    newNode->accumulatedRussianRouletteFactors = thisNode->accumulatedRussianRouletteFactors;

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

    if ( thisNode->m_hit.getMaterial() == nullptr || !thisNode->m_hit.getMaterial()->hasEmission() ) {
        Logger::reportMessage("LightDirSampler", Logger::ERROR, "CLightDirSampler::evalPdf", "No EDF");
        return false;
    }
    // More efficient with extra params?

    outDir = (newNode->m_hit.getPoint()).subtract(thisNode->m_hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = java::Math::sqrt(dist2);
    outDir = outDir.multiplyByInverse(static_cast<double>(dist), epsilon);

    // EDF sampling
    if ( thisNode->m_hit.getMaterial() == nullptr || !thisNode->m_hit.getMaterial()->hasEmission() ) {
        pdfDir = 0.0;
    } else {
        bool shadingPointOk = false;
        SurfaceShadingPoint lightShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return 0.0;
        }
        thisNode->m_hit.getMaterial()->emissionEvaluate(&lightShadingPoint, outDir, ScatteringComponent::DIFFUSE, &pdfDir);
    }

    if ( pdfDir < 0.0 ) {
        // Back face of a light does not radiate !
        return 0.0;
    }

    cosA = -outDir.dotProduct(newNode->m_normal);

    return pdfDir * cosA / dist2;
}

#endif
