#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/PixelSampler.h"

bool
PixelSampler::sample(
    const CameraRaySampler *camera,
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
    Vector3Dd dir;

    // Pre-conditions: 1. thisNode == eye 2. prevNode == nullptr 3. SetPixel called

    // Sample direction
    dir = camera->generateDirection(m_px + x1, m_py + x2);
    double distPixel2 = dir.lengthSquared();
    double distPixel = java::Math::sqrt(distPixel2);
    dir = dir.multiplyByInverse(static_cast<double>(distPixel), epsilon);

    double cosPixel = java::Math::abs(camera->getFront().dotProduct(dir));

    const double pixelArea = camera->getViewPlaneWidth() / camera->getViewportXSize() *
        (camera->getViewPlaneHeight() / camera->getViewportYSize());
    double pdfDir = ((1.0 / pixelArea) * // 1 / Area pixel
                     (distPixel2 / cosPixel));  // Spherical angle measure

    // Determine ray type
    thisNode->m_rayType = PathRayType::STARTS;
    newNode->m_inBsdf = thisNode->m_outBsdf; // The camera can be placed in a medium

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->m_rayType = PathRayType::STOPS;
        return false;
    }

    // "Bsdf" in thisNode

    // Potential is one for all directions through a pixel
    thisNode->m_bsdfEval = ColorRgb(1.0, 1.0, 1.0);

    // Make sure evaluation of eye components always includes the diff ref.
    thisNode->m_bsdfComp.Clear();
    thisNode->m_bsdfComp.Fill(thisNode->m_bsdfEval, ScatteringComponent::REFLECTION_DIFFUSE);

    // Component propagation
    thisNode->m_usedComponents = ScatteringComponent::NONE; // the eye...
    newNode->m_accUsedComponents = thisNode->m_accUsedComponents | thisNode->m_usedComponents;

    newNode->accumulatedRussianRouletteFactors = thisNode->accumulatedRussianRouletteFactors; // No russian roulette

    return true;
}

void
PixelSampler::SetPixel(const CameraRaySampler *defaultCamera, int nx, int ny, const CameraRaySampler *camera) {
    if ( camera == nullptr ) {
        // Primary camera
        camera = defaultCamera;
    }

    m_px = static_cast<double>(nx);
    m_py = static_cast<double>(ny);
}

double
PixelSampler::evalPDF(
    const CameraRaySampler *camera,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double epsilon,
    int /*flags*/,
    double * /*pdf*/,
    double * /*pdfRR*/)
{
    double dist2;
    double dist;
    double cosA;
    double cosB;
    double pdf;
    Vector3Dd outDir;

    // More efficient with extra params?
    outDir = (newNode->m_hit.getPoint()).subtract(thisNode->m_hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = java::Math::sqrt(dist2);
    outDir = outDir.multiplyByInverse(static_cast<double>(dist), epsilon);

    // pdf = 1 / A_pixel transformed to area measure

    cosA = thisNode->m_normal.dotProduct(outDir);

    // pdf = 1/APixel * (r^2 / cos(dir, eyeNormal) * (cos(dir, patchNormal) / d^2)
    //                 |__> to spherical.angle           |__> to area on patch

    // Three cosines : r^2 / cos = 1 / cos^3 since r is length
    // of viewing ray to the pixel.
    const double pixelArea = camera->getViewPlaneWidth() / camera->getViewportXSize() *
        (camera->getViewPlaneHeight() / camera->getViewportYSize());
    pdf = 1.0 / (pixelArea * cosA * cosA * cosA);

    cosB = -newNode->m_normal.dotProduct(outDir);
    pdf = pdf * cosB / dist2;

    return pdf;
}

#endif
