#include <cstdlib>

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

#ifdef RAYTRACING_ENABLED

/**
Importon tracing
*/
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapImportance.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
#include "vsdk/toolkit/raycasting/photonMap/Importon.h"
#include "vsdk/toolkit/raycasting/photonMap/ScreenSampler.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
/**
Store a importon/poton. Some acceptance tests are performed first
**/
bool
PhotonMapImportance::hasDiffuseOrGlossy(SimpleRaytracingPathNode *node, double epsilon) {
    const PhongMaterial *material = node->hit.getPatch()->getMaterial();
    if ( material != nullptr ) {
        return !PhotonMap::zeroAlbedo(material, &node->hit,
                           ScatteringComponent::SCATTERING_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY,
                           epsilon);
    } else {
        return false;
    }
}

bool
PhotonMapImportance::bounceDiffuseOrGlossy(const SimpleRaytracingPathNode *node) {
    return node->getUsedComponents() & (ScatteringComponent::SCATTERING_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY);
}

bool
PhotonMapImportance::doImportanceStore(ImportanceMap *map, SimpleRaytracingPathNode *node, const ColorRgb &importance, double epsilon) {
    if ( PhotonMapImportance::hasDiffuseOrGlossy(node, epsilon) ) {
        double importanceF = static_cast<double>(importance.average());
        double potentialF = 1.0;

        // Compute footprint
        double footprintF = 1.0;

        Importon importon(node->hit.getPoint(), importanceF, potentialF, footprintF, node->getInDirF());

        return map->addPhoton(importon, node->hit.getNormal(), 0);
    } else {
        return false;
    }
}

// Returns whether a valid potential path was returned.
bool
PhotonMapImportance::tracePotentialPath(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    PhotonMapState &photonMapState,
    PhotonMapConfig &photonMapConfig,
    double epsilon)
{
    SimpleRaytracingPathNode *path = photonMapConfig.biPath.eyePath;
    const SamplerConfig &scfg = photonMapConfig.eyeConfig;

    // Eye node
    path = scfg.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, path, Rand48::drand48(), Rand48::drand48(), ScatteringComponent::SCATTERING_ALL, epsilon);
    if ( path == nullptr ) {
        return false;
    }
    photonMapConfig.biPath.eyePath = path;  // In case no nodes were present

    double importanceR = 1.0;
    double importanceG = 1.0;
    double importanceB = 1.0;

    // Adjust importance for eye ray
    double factor = static_cast<double>(path->getGeometricFactor() / path->getPdfFromPrev());
    importanceR *= factor;
    importanceG *= factor;
    importanceB *= factor;

    bool indirectImportance = false; // Can we store in the indirect importance map

    // New node
    path->ensureNext();
    SimpleRaytracingPathNode *node = path->next();

    // Keep tracing nodes until sampling fails, store importons along the way

    double x1;
    double x2;

    x1 = Rand48::drand48();
    x2 = Rand48::drand48();

    while ( scfg.traceNode(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            node,
            x1,
            x2,
            indirectImportance ? ScatteringComponent::SCATTERING_SPECULAR : ScatteringComponent::SCATTERING_ALL,
            epsilon
            ) ) {
        // Successful trace
        const SimpleRaytracingPathNode *prev = node->previous();

        // Determine scatter type
        bool didDG = PhotonMapImportance::bounceDiffuseOrGlossy(prev);
        bool tooClose = (node->getGeometricFactor() > photonMapState.gThreshold);

        if ( didDG && !tooClose ) {
            indirectImportance = true;
        }

        // Adjust importance
        importanceR *= prev->getBsdfEval().getR();
        importanceG *= prev->getBsdfEval().getG();
        importanceB *= prev->getBsdfEval().getB();
        factor = static_cast<double>(node->getGeometricFactor() / node->getPdfFromPrev());
        importanceR *= factor;
        importanceG *= factor;
        importanceB *= factor;

        // Store in map
        ImportanceMap *imap = (indirectImportance ? photonMapConfig.importanceMap :
                                photonMapConfig.importanceCMap);
        if ( imap ) {
            PhotonMapImportance::doImportanceStore(imap, node, ColorRgb(importanceR, importanceG, importanceB), epsilon);
        }

        // New node
        node->ensureNext();
        node = node->next();
        x1 = Rand48::drand48();
        x2 = Rand48::drand48();
    }

    return true;
}

void
PhotonMapImportance::tracePotentialPaths(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    int numberOfPaths,
    PhotonMapState &photonMapState,
    PhotonMapConfig &photonMapConfig,
    double epsilon)
{
    // Fill in config structures
    photonMapConfig.eyeConfig.maxDepth = 7; // Maximum of 4 specular bounces
    photonMapConfig.eyeConfig.minDepth = 3;

    for ( int i = 0; i < numberOfPaths; i++ ) {
        PhotonMapImportance::tracePotentialPath(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            photonMapState,
            photonMapConfig,
            epsilon);
    }

    photonMapConfig.eyeConfig.maxDepth = 1; // Back to NEE state
    photonMapConfig.eyeConfig.minDepth = 1;
}

#endif
