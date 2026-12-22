#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/raytracing/EyeSampler.h"

bool
EyeSampler::sample(
    const CameraRaySampler *camera,
    const SceneQuery */*sceneQuery*/,
    SceneQueryWorkspace */*sceneSceneQueryWorkspace*/,
    RpkBackground */*sceneBackground*/,
    SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double /*x1*/,
    double /*x2*/,
    double /*epsilon*/,
    bool /*doRR*/,
    int /*flags*/)
{
    if ( prevNode != nullptr || thisNode != nullptr ) {
        Logger::reportMessage("EyeSampler", Logger::WARNING, "EyeSampler::sample", "Not first node in path ?!");
    }

    // Just fill in newNode with camera data. Appropriate pdf fields are set to 1

    newNode->m_depth = 0; // We expect this to be the first node in an eye path
    newNode->m_rayType = PathRayType::STOPS;

    // Choose eye : N/A
    // Choose point on eye : N/A

    // Fake a hit record
    RpkRayHit *hit = &newNode->m_hit;

    // Shading frame: X to the right of the image, Y downwards, Z the viewing direction
    const Vector3Dd eyePosition = camera->getEyePosition();
    const Vector3Dd right = camera->getLeft().multiply(-1.0);
    const Vector3Dd down = camera->getUp().multiply(-1.0);
    hit->init(nullptr, &eyePosition, &camera->getFront(), nullptr);
    hit->setNormal(&camera->getFront());
    unsigned int newFlags = hit->getFlags() | RayHitFlag::NORMAL | RayHitFlag::SHADING_FRAME;
    hit->setFlags(newFlags);
    hit->setShadingFrame(&right, &down, &camera->getFront());

    newNode->m_normal = newNode->m_hit.getNormal();
    newNode->m_G = 1.0;

    // outDir's not filled in
    newNode->m_pdfFromPrev = 1.0; // Differential eye area cancels out with computing the flux

    newNode->m_pdfFromNext = 0.0; // Eye cannot be hit accidentally, this pdf is never used

    newNode->m_useBsdf = nullptr;
    newNode->m_inBsdf = nullptr;
    newNode->m_outBsdf = nullptr;

    // Component propagation
    newNode->m_accUsedComponents = ScatteringComponent::NONE; // Eye had no accumulated comps.

    newNode->accumulatedRussianRouletteFactors = 1.0; // No russian roulette

    return true;
}

double
EyeSampler::evalPDF(
    const CameraRaySampler * /*camera*/,
    SimpleRaytracingPathNode */*thisNode*/,
    SimpleRaytracingPathNode */*newNode*/,
    double /*epsilon*/,
    int /*flags*/,
    double * /*probabilityDensityFunction*/,
    double * /*probabilityDensityFunctionRR*/) {
    return 1.0;
}

#endif
