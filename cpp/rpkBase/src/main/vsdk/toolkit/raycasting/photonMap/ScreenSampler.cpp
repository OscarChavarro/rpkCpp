#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/raycasting/photonMap/ScreenSampler.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"

/**
newNode gets filled, others may change
*/
bool
ScreenSampler::sample(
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
    bool /* doRR */,
    int /* flags */)
{
    Vector3Dd dir;

    // Pre-condition2: 1. thisNode == eye 2. prevNode == nullptr 3. SetPixel called

    // Sample direction
    dir = camera->generateDirection(camera->getViewportXSize() * x1, camera->getViewportYSize() * x2);
    double distScreen2 = dir.lengthSquared();
    double distScreen = java::Math::sqrt(distScreen2);
    dir = dir.multiplyByInverse(static_cast<double>(distScreen), epsilon);

    double cosScreen = java::Math::abs(camera->getFront().dotProduct(dir));

    double pdfDir = ((1.0 / (camera->getViewPlaneWidth() * camera->getViewPlaneHeight())) * // 1 / Area screen
                     (distScreen2 / cosScreen));  // Spherical angle measure

    // Determine ray type
    thisNode->setRayType(PathRayType::STARTS);
    newNode->inBsdf = thisNode->outBsdf; // The camera can be placed in a medium

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->setRayType(PathRayType::STOPS);
        return false;
    }

    // "Bsdf" in thisNode

    // Potential is one for all directions through a pixel
    thisNode->setBsdfEval(ColorRgb(1.0, 1.0, 1.0));

    // Make sure evaluation of eye components always includes the diff ref.
    thisNode->bsdfComp.Clear();
    thisNode->bsdfComp.Fill(thisNode->getBsdfEval(), ScatteringComponent::REFLECTION_DIFFUSE);

    // Component propagation
    thisNode->setUsedComponents(ScatteringComponent::NONE); // The eye...
    newNode->setAccUsedComponents(thisNode->getAccUsedComponents() | thisNode->getUsedComponents());
    return true;
}

double
ScreenSampler::evalPDF(
    const CameraRaySampler *camera,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double epsilon,
    int /*flags*/,
    double * /*probabilityDensityFunction*/,
    double * /*probabilityDensityFunctionRR*/)
{
    double dist2;
    double dist;
    double cosA;
    double cosB;
    double probabilityDensityFunction;
    Vector3Dd outDir;

    // More efficient with extra params?
    outDir = (newNode->hit.getPoint()).subtract(thisNode->hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = java::Math::sqrt(dist2);
    outDir = outDir.multiplyByInverse(static_cast<double>(dist), epsilon);

    // probabilityDensityFunction = 1 / A_screen transformed to area measure
    cosA = thisNode->getNormal().dotProduct(outDir);

    // probabilityDensityFunction = 1/Apix * (r^2 / cos(dir, eyeNormal) * (cos(dir, patchNormal) / d^2)
    //                 |__> to spherical angle           |__> to area on patch

    // Three cosines : r^2 / cos = 1 / cos^3 since r is length
    // of viewing ray to the screen.
    probabilityDensityFunction = 1.0 /
        (camera->getViewPlaneHeight() * camera->getViewPlaneWidth() * cosA * cosA * cosA);

    cosB = -newNode->getNormal().dotProduct(outDir);
    probabilityDensityFunction = PathVertex::areaDensity(probabilityDensityFunction, cosB, dist2);

    return probabilityDensityFunction;
}

#endif

