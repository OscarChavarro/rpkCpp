#include <stdlib.h>

#include <stdio.h>

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/EyeSampler.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightSampler.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightDirSampler.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapSampler.h"
#include "vsdk/toolkit/raycasting/photonMap/ScreenSampler.h"
#include "vsdk/toolkit/raycasting/photonMap/Photon.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapImportance.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

// To adjust photonMapGetRadiance returns
bool PhotonMapRadianceMethod::doingLocalRayCasting = false;

void
PhotonMapRadianceMethod::appendStatsText(char *buffer, int *offset, const char *format, ...) {
    if ( *offset >= PHOTON_MAP_STRING_LENGTH - 1 ) {
        return;
    }

    va_list arguments;
    va_start(arguments, format);
    const int available = PHOTON_MAP_STRING_LENGTH - *offset;
    const int written = vsnprintf(&buffer[*offset], available, format, arguments);
    va_end(arguments);

    if ( written <= 0 ) {
        return;
    }
    if ( written >= available ) {
        *offset = PHOTON_MAP_STRING_LENGTH - 1;
    } else {
        *offset += written;
    }
}

PhotonMapRadianceMethod::PhotonMapRadianceMethod(
    PhotonMapState &inPhotonMapState,
    PhotonMapConfig &inPhotonMapConfig):
    photonMapState(inPhotonMapState),
    photonMapConfig(inPhotonMapConfig)
{
    photonMapState.setDefaults();
    className = PHOTON_MAP;
}

PhotonMapRadianceMethod::~PhotonMapRadianceMethod() {
}

const char *
PhotonMapRadianceMethod::getRadianceMethodName() const {
    return "Photon map";
}

/**
For counting how much CPU time was used for the computations
*/
void
PhotonMapRadianceMethod::photonMapRadiosityUpdateCpuSecs() {
    const long long t = System::nanoTime();
    photonMapState.cpuSecs += ((double)(
        ((double)(t - photonMapState.lastClock)) / 1000000000.0));
    photonMapState.lastClock = t;
}

RpkElement *
PhotonMapRadianceMethod::createPatchData(Patch * /*patch*/) {
    return NULL;
}

void
PhotonMapRadianceMethod::destroyPatchData(Patch * /*patch*/) {
}

void
PhotonMapRadianceMethod::photonMapChooseSurfaceSampler(SurfaceSampler **samplerPtr) {
    if ( *samplerPtr != NULL ) {
        delete *samplerPtr;
    }

    if ( photonMapState.usePhotonMapSampler ) {
        *samplerPtr = new PhotonMapSampler;
    } else {
        *samplerPtr = new BsdfSampler;
    }
}

/**
Initializes the computations for the current scene (if any)
*/
void
PhotonMapRadianceMethod::initialize(Scene *scene, ToneMappingContext *toneMapOptions) {
    System::err.printf("Photon map activated\n");

    if ( toneMapOptions == NULL ) {
        Logger::reportMessage("PhotonMapRadianceMethod", Logger::FATAL_ERROR, "PhotonMapRadianceMethod::initialize", "Tone mapping context not provided");
    }

    photonMapState.lastClock = System::nanoTime();
    photonMapState.cpuSecs = 0.0;
    photonMapState.sceneArea = scene->getRadiometry().getTotalArea();
    photonMapState.gIterationNumber = 0;
    photonMapState.cIterationNumber = 0;
    photonMapState.iterationNr = 0;
    photonMapState.iterationNumber = 0;
    photonMapState.runStopNumber = 0;
    photonMapState.totalGPaths = 0;
    photonMapState.totalCPaths = 0;
    photonMapState.totalIPaths = 0;

    if ( photonMapConfig.screen ) {
        delete photonMapConfig.screen;
    }
    const CameraRaySampler raySampler(*scene->camera);
    photonMapConfig.screen = new ScreenBuffer(NULL, &raySampler, toneMapOptions);

    if ( photonMapConfig.lightList ) {
        delete photonMapConfig.lightList;
        photonMapConfig.lightList = NULL;
    }
    photonMapConfig.lightList = new LightList(scene->lightSourcePatchList);

    // mainInitApplication samplers

    photonMapConfig.lightConfig.releaseVars();
    photonMapConfig.eyeConfig.releaseVars();

    SamplerConfig *cfg = &photonMapConfig.eyeConfig;

    cfg->pointSampler = new EyeSampler;

    cfg->dirSampler = new ScreenSampler;

    photonMapChooseSurfaceSampler(&cfg->surfaceSampler);
    cfg->surfaceSampler->SetComputeFromNextPdf(false);
    cfg->neSampler = NULL;

    cfg->minDepth = 1;
    cfg->maxDepth = 1;  // Only eye point needed, for Particle tracing test

    cfg = &photonMapConfig.lightConfig;

    cfg->pointSampler = new UniformLightSampler(photonMapConfig.lightList);
    cfg->dirSampler = new LightDirSampler;
    photonMapChooseSurfaceSampler(&cfg->surfaceSampler);
    // cfg->surfaceSampler = new PhotonMapSampler; //new BsdfSampler;
    cfg->surfaceSampler->SetComputeFromNextPdf(false);  // Only 1 pdf

    cfg->minDepth = photonMapState.minimumLightPathDepth;
    cfg->maxDepth = photonMapState.maximumLightPathDepth;

    photonMapState.rayStatistics.clear();

    // mainInitApplication the photon map

    if ( photonMapConfig.map ) {
        delete photonMapConfig.map;
    }
    photonMapConfig.map = new PhotonMap(
        photonMapState,
        &photonMapState.reconGPhotons,
        photonMapState.precomputeGIrradiance);

    if ( photonMapConfig.importanceMap ) {
        delete photonMapConfig.importanceMap;
    }
    photonMapConfig.importanceMap = new ImportanceMap(
        photonMapState,
        &photonMapState.reconIPhotons,
        &photonMapState.gImpScale);

    if ( photonMapConfig.importanceCMap ) {
        delete photonMapConfig.importanceCMap;
    }
    photonMapConfig.importanceCMap = new ImportanceMap(
        photonMapState,
        &photonMapState.reconIPhotons,
        &photonMapState.cImpScale);

    if ( photonMapConfig.causticMap ) {
        delete photonMapConfig.causticMap;
    }
    photonMapConfig.causticMap = new PhotonMap(photonMapState, &photonMapState.reconCPhotons);
}

/**
Adapted from bi-directional path, this is a bit overkill for here
*/
ColorRgb
PhotonMapRadianceMethod::phtnMapDCompPxlFluxEstmt(
    const CameraRaySampler *camera,
    PhotonMapConfig *config,
    const RadianceMethod * /*radianceMethod*/,
    double epsilon)
{
    BiPath *bp = &config->biPath;
    SimpleRaytracingPathNode *eyePrevNode;
    SimpleRaytracingPathNode *lightPrevNode;
    ColorRgb oldBsdfL;
    ColorRgb oldBsdfE;
    BsdfComp oldBsdfCompL;
    BsdfComp oldBsdfCompE;
    double oldPdfL;
    double oldPdfE;
    double oldRRPdfL;
    double oldRRPdfE;
    double oldPdfLP = 0.0;
    double oldPdfEP = 0.0;
    double oldRRPdfLP = 0.0;
    double oldRRPdfEP = 0.0;
    ColorRgb f;
    SimpleRaytracingPathNode *eyeEndNode;
    SimpleRaytracingPathNode *lightEndNode;

    // Store PDF and BSDF evaluations that will be overwritten
    eyeEndNode = bp->eyeEndNode;
    lightEndNode = bp->lightEndNode;
    eyePrevNode = eyeEndNode->previous();
    lightPrevNode = lightEndNode->previous();

    oldBsdfL = lightEndNode->getBsdfEval();
    oldBsdfCompL = lightEndNode->bsdfComp;

    oldBsdfE = eyeEndNode->getBsdfEval();
    oldBsdfCompE = eyeEndNode->bsdfComp;

    oldPdfL = lightEndNode->getPdfFromNext();

    oldRRPdfL = lightEndNode->getRrPdfFromNext();

    if ( lightPrevNode ) {
        oldPdfLP = lightPrevNode->getPdfFromNext();
        oldRRPdfLP = lightPrevNode->getRrPdfFromNext();
    }

    oldPdfE = eyeEndNode->getPdfFromNext();
    oldRRPdfE = eyeEndNode->getRrPdfFromNext();

    if ( eyePrevNode ) {
        oldPdfEP = eyePrevNode->getPdfFromNext();
        oldRRPdfEP = eyePrevNode->getRrPdfFromNext();
    }

    // Connect the sub-paths
    bp->geomConnect =
            SamplerConfig::pathNodeConnect(camera, eyeEndNode, lightEndNode,
                            &config->eyeConfig, &config->lightConfig,
                            CONNECT_EL | CONNECT_LE,
                            epsilon,
                            ScatteringComponent::SCATTERING_ALL, ScatteringComponent::SCATTERING_ALL, &bp->dirEL);

    bp->dirLE = bp->dirEL.multiply(-1);

    // Evaluate radiance and probabilityDensityFunction and weight
    f = bp->evalRadiance();

    double factor = 1.0 / ((double)(bp->evalPdfAcc()));

    f = ColorRgb(factor * f.getR(), factor * f.getG(), factor * f.getB()); // Flux estimate

    // Restore old values
    lightEndNode->setBsdfEval(oldBsdfL);
    lightEndNode->bsdfComp = oldBsdfCompL;

    eyeEndNode->setBsdfEval(oldBsdfE);
    eyeEndNode->bsdfComp = oldBsdfCompE;

    lightEndNode->setPdfFromNext(oldPdfL);
    lightEndNode->setRrPdfFromNext(oldRRPdfL);

    if ( lightPrevNode ) {
        lightPrevNode->setPdfFromNext(oldPdfLP);
        lightPrevNode->setRrPdfFromNext(oldRRPdfLP);
    }

    eyeEndNode->setPdfFromNext(oldPdfE);
    eyeEndNode->setRrPdfFromNext(oldRRPdfE);

    if ( eyePrevNode ) {
        eyePrevNode->setPdfFromNext(oldPdfEP);
        eyePrevNode->setRrPdfFromNext(oldRRPdfEP);
    }

    return f;
}

/**
Test next event estimator to the screen. The result is standard
particle tracing, although constructing global & caustic together
does not give correct display
*/
void
PhotonMapRadianceMethod::photonMapDoScreenNEE(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    PhotonMapConfig *config,
    const RadianceMethod *radianceMethod,
    double epsilon)
{
    int nx;
    int ny;
    double pixX;
    double pixY;
    ColorRgb f;
    const BiPath *bp = &config->biPath;

    if ( config->currentMap == config->importanceMap ) {
        return;
    }

    // First we need to determine if the lightEndNode can be seen from
    // the camera. At the same time the pixel hit is computed
    if ( RayTools::eyeNodeVisible(
            camera,
            sceneQuery,
            sceneWorldSceneQueryWorkspace,
            bp->eyeEndNode,
            bp->lightEndNode,
            &pixX,
            &pixY,
            epsilon) ) {
        // Visible !
        f = phtnMapDCompPxlFluxEstmt(camera, config, radianceMethod, epsilon);

        config->screen->getPixel(pixX, pixY, &nx, &ny);

        double factor;

        if ( config->currentMap == config->map ) {
            factor = (ScreenBuffer::computeFluxToRadFactor(camera, nx, ny, epsilon)
                      / ((double)(photonMapState.totalGPaths)));
        } else {
            factor = (ScreenBuffer::computeFluxToRadFactor(camera, nx, ny, epsilon)
                      / ((double)(photonMapState.totalCPaths)));
        }

        f = ColorRgb(factor * f.getR(), factor * f.getG(), factor * f.getB());

        config->screen->add(nx, ny, f);
    }
}


/**
Store a photon. Some acceptance tests are performed first
*/
bool
PhotonMapRadianceMethod::photonMapDoPhotonStore(
    const CameraRaySampler *camera,
    SimpleRaytracingPathNode *node,
    ColorRgb power, double epsilon)
{
    if ( node->hit.getPatch() != NULL && node->hit.getPatch()->getMaterial() != NULL ) {
        // Only add photons on surfaces with a certain reflection
        // coefficient (none without material)

        const PhongMaterial *bsdf = node->hit.getPatch()->getMaterial();

        if ( !PhotonMap::zeroAlbedo(bsdf, &node->hit, ScatteringComponent::SCATTERING_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY, epsilon) ) {
            Photon photon(node->hit.getPoint(), power, node->getInDirF());

            // Determine photon flags
            short flags = 0;

            if ( node->getDepth() == 1 ) {
                // Direct light photon
                flags |= DIRECT_LIGHT_PHOTON;
            }

            if ( photonMapState.densityControl == NO_DENSITY_CONTROL ) {
                return photonMapConfig.currentMap->addPhoton(photon, node->hit.getNormal(), flags);
            } else {
                double reqDensity;
                if ( photonMapState.densityControl == CONSTANT_RD ) {
                    reqDensity = photonMapState.constantRD;
                } else {
                    reqDensity = photonMapConfig.currentImpMap->getRequiredDensity(
                            camera,
                            node->hit.getPoint(),
                            node->hit.getNormal());
                }

                return photonMapConfig.currentMap->DC_AddPhoton(photon, node->hit, reqDensity, flags);
            }
        }
    }
    return false;
}

/**
Handle one path : store at all end positions and for testing, connect to the eye
*/
void
PhotonMapRadianceMethod::photonMapHandlePath(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    PhotonMapConfig *config,
    const RadianceMethod *radianceMethod,
    double epsilon)
{
    bool lDone;
    BiPath *bp = &config->biPath;
    ColorRgb accPower(1.0, 1.0, 1.0);
    double factor;

    // Iterate over all light nodes
    bp->lightSize = 1;
    SimpleRaytracingPathNode *currentNode = bp->lightPath;

    bp->eyeSize = 1;
    bp->eyeEndNode = bp->eyePath;
    bp->geomConnect = 1.0; // No connection yet

    lDone = false;
    while ( !lDone ) {
        // Adjust accPower
        factor = ((double)(currentNode->getGeometricFactor() / currentNode->getPdfFromPrev()));
        accPower = ColorRgb(
            factor * accPower.getR(),
            factor * accPower.getG(),
            factor * accPower.getB());

        // Store photon, but not emitted light
        if ( config->currentMap == config->map ) {
            // Store
            if ( bp->lightSize > 1 && photonMapDoPhotonStore(camera, currentNode, accPower, epsilon) ) {
                // Screen next event estimation for testing
                bp->lightEndNode = currentNode;
                photonMapDoScreenNEE(camera, sceneQuery, sceneWorldSceneQueryWorkspace, config, radianceMethod, epsilon);
            }
        } else {
            // Caustic map...
            // Store
            if ( bp->lightSize > 2 && photonMapDoPhotonStore(camera, currentNode, accPower, epsilon) ) {
                // Screen next event estimation for testing

                bp->lightEndNode = currentNode;
                photonMapDoScreenNEE(camera, sceneQuery, sceneWorldSceneQueryWorkspace, config, radianceMethod, epsilon);
            }
        }

        // Account for bsdf, node that for the first node, this accounts
        // for the emitted radiance.
        if ( !(currentNode->ends()) ) {
            accPower = ColorRgb(
                accPower.getR() * currentNode->getBsdfEval().getR(),
                accPower.getG() * currentNode->getBsdfEval().getG(),
                accPower.getB() * currentNode->getBsdfEval().getB());

            currentNode = currentNode->next();
            bp->lightSize++;
        } else {
            lDone = true;
        }
    }
}

void
PhotonMapRadianceMethod::photonMapTracePath(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    PhotonMapConfig *config,
    int bsdfFlags,
    double epsilon) {
    config->biPath.eyePath = config->eyeConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config->biPath.eyePath, epsilon);

    // Use qmc for light sampling
    SimpleRaytracingPathNode *path = config->biPath.lightPath;

    // First node
    double x1 = Rand48::drand48(); // nrs[0] * RECIP
    double x2 = Rand48::drand48(); // nrs[1] * RECIP

    path = config->lightConfig.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, path, x1, x2, bsdfFlags, epsilon);
    if ( path == NULL ) {
        return;
    }

    config->biPath.lightPath = path;  // In case no nodes were present

    path->ensureNext();

    // Second node
    SimpleRaytracingPathNode *node = path->next();
    x1 = Rand48::drand48(); // nrs[2] * RECIP
    x2 = Rand48::drand48(); // nrs[3] * RECIP // 4D Niederreiter...

    if ( config->lightConfig.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, node, x1, x2, bsdfFlags, epsilon) ) {
        // Successful trace
        node->ensureNext();
        config->lightConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, node->next(), epsilon, bsdfFlags);
    }
}

void
PhotonMapRadianceMethod::photonMapTracePaths(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    PhotonMapConfig *config,
    int numberOfPaths,
    double epsilon,
    int bsdfFlags,
    const RadianceMethod *radianceMethod)
{
    // Fill in config structures
    for ( int i = 0; i < numberOfPaths; i++ ) {
        photonMapTracePath(camera, sceneQuery, sceneWorldSceneQueryWorkspace, sceneBackground, config, bsdfFlags, epsilon);
        photonMapHandlePath(camera, sceneQuery, sceneWorldSceneQueryWorkspace, config, radianceMethod, epsilon);
    }
}

void
PhotonMapRadianceMethod::photonMapBRRealIteration(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    const RadianceMethod *radianceMethod,
    double epsilon)
{
    photonMapState.iterationNumber++;

    System::err.printf("PhotonMapRadianceMethod Iteration %li\n", ((long)(photonMapState.iterationNumber)));

    if ( (photonMapState.iterationNumber > 1) && (photonMapState.doGlobalMap || photonMapState.doCausticMap) ) {
        double scaleFactor = (((double)(photonMapState.iterationNumber)) - 1.0) / ((double)(photonMapState.iterationNumber));
        photonMapConfig.screen->scaleRadiance(scaleFactor);
    }

    if ( photonMapState.densityControl == IMPORTANCE_RD
      && photonMapState.doImportanceMap ) {
        photonMapState.iterationNr++;
        photonMapConfig.currentMap = photonMapConfig.importanceMap;
        photonMapState.totalIPaths = photonMapState.iterationNr * photonMapState.iPathsPerIteration;
        photonMapConfig.currentMap->setTotalPaths(photonMapState.totalIPaths);
        photonMapConfig.importanceCMap->setTotalPaths(photonMapState.totalIPaths);

        PhotonMapImportance::tracePotentialPaths(
            camera,
            sceneQuery,
            sceneWorldSceneQueryWorkspace,
            sceneBackground,
            ((int)(photonMapState.iPathsPerIteration)),
            photonMapState,
            photonMapConfig,
            epsilon);

        System::err.printf("Total potential paths : %li, Total rays %lld\n",
                photonMapState.totalIPaths,
                photonMapState.rayStatistics.getRays());
    }

    // Global map
    if ( photonMapState.doGlobalMap ) {
        photonMapState.gIterationNumber++;
        photonMapConfig.currentMap = photonMapConfig.map;
        photonMapState.totalGPaths = photonMapState.gIterationNumber * photonMapState.gPathsPerIteration;
        photonMapConfig.currentMap->setTotalPaths(photonMapState.totalGPaths);

        // Set correct importance map: indirect importance
        photonMapConfig.currentImpMap = photonMapConfig.importanceMap;

        photonMapTracePaths(
                camera,
                sceneQuery,
                sceneWorldSceneQueryWorkspace,
                sceneBackground,
                &photonMapConfig,
                ((int)(photonMapState.gPathsPerIteration)),
                epsilon,
                ScatteringComponent::SCATTERING_ALL,
                radianceMethod);

        System::err.printf("Global map: ");
        photonMapConfig.map->printStats(&System::err);
    }

    // Caustic map
    if ( photonMapState.doCausticMap ) {
        photonMapState.cIterationNumber++;
        photonMapConfig.currentMap = photonMapConfig.causticMap;
        photonMapState.totalCPaths = photonMapState.cIterationNumber * photonMapState.cPathsPerIteration;
        photonMapConfig.currentMap->setTotalPaths(photonMapState.totalCPaths);

        // Set correct importance map: direct importance
        photonMapConfig.currentImpMap = photonMapConfig.importanceCMap;

        photonMapTracePaths(
            camera,
            sceneQuery,
            sceneWorldSceneQueryWorkspace,
            sceneBackground,
            &photonMapConfig,
            ((int)(photonMapState.cPathsPerIteration)),
            epsilon,
            ScatteringComponent::SCATTERING_SPECULAR);

        System::err.printf("Caustic map: ");
        photonMapConfig.causticMap->printStats(&System::err);
    }
}

/**
Performs one step of the radiance computations. The goal most often is
to fill in a RGB color for display of each patch and/or vertex. These
colors are used for hardware rendering if the default hardware rendering
method is not updated in this file
*/
bool
PhotonMapRadianceMethod::doStep(Scene *scene, bool /*backfaceCulling*/, double epsilon) {
    photonMapState.lastClock = System::nanoTime();

    // The rays of the iteration are counted in the method's statistics
    SceneQueryWorkspace *workspace = scene->getSceneQueryWorkspace();
    RenderRayStatistics *previousStatistics = workspace->getRayStatistics();
    workspace->setRayStatistics(&photonMapState.rayStatistics);
    const CameraRaySampler raySampler(*scene->camera);
    photonMapBRRealIteration(&raySampler, scene->getSceneQuery(), workspace, scene->background, this, epsilon);
    workspace->setRayStatistics(previousStatistics);
    photonMapRadiosityUpdateCpuSecs();

    photonMapState.runStopNumber++;

    return false; // Done. Return false if you want the computations to continue
}

/**
Undoes the effect of mainInitApplication() and all side-effects of Step()
*/
void
PhotonMapRadianceMethod::terminate(ArrayList<Patch *> */*scenePatches*/) {
    if ( photonMapConfig.screen ) {
        delete photonMapConfig.screen;
        photonMapConfig.screen = NULL;
    }

    photonMapConfig.lightConfig.releaseVars();
    photonMapConfig.eyeConfig.releaseVars();

    if ( photonMapConfig.map ) {
        delete photonMapConfig.map;
        photonMapConfig.map = NULL;
    }

    if ( photonMapConfig.importanceMap ) {
        delete photonMapConfig.importanceMap;
        photonMapConfig.importanceMap = NULL;
    }

    if ( photonMapConfig.importanceCMap ) {
        delete photonMapConfig.importanceCMap;
        photonMapConfig.importanceCMap = NULL;
    }

    if ( photonMapConfig.causticMap ) {
        delete photonMapConfig.causticMap;
        photonMapConfig.causticMap = NULL;
    }

    if ( photonMapConfig.lightList ) {
        delete photonMapConfig.lightList;
        photonMapConfig.lightList = NULL;
    }
}

/**
Returns the radiance emitted in the node related direction
*/
ColorRgb
PhotonMapRadianceMethod::getNodeGRadiance(SimpleRaytracingPathNode *node, double epsilon) const {
    ColorRgb col;

    photonMapConfig.map->doBalancing(photonMapState.balanceKDTree);
    Vector3Dd inDirF = node->getInDirF();
    col = photonMapConfig.map->reconstruct(&node->hit, inDirF,
                                           node->useBsdf,
                                           node->inBsdf, node->outBsdf, epsilon);
    return col;
}

/**
Returns the radiance emitted in the node related direction
*/
ColorRgb
PhotonMapRadianceMethod::getNodeCRadiance(SimpleRaytracingPathNode *node, double epsilon) const {
    ColorRgb col;

    photonMapConfig.causticMap->doBalancing(photonMapState.balanceKDTree);

    Vector3Dd inDirF = node->getInDirF();
    col = photonMapConfig.causticMap->reconstruct(&node->hit, inDirF,
                                                          node->useBsdf,
                                                          node->inBsdf, node->outBsdf, epsilon);
    return col;
}

ColorRgb
PhotonMapRadianceMethod::getRadiance(
    const CameraRaySampler *camera,
    const Patch *patch,
    double u,
    double v,
    Vector3Dd dir,
    bool /*smoothShading*/,
    double epsilon) const
{
    RpkRayHit hit;
    Vector3Dd point;
    const PhongMaterial *bsdf = patch->getMaterial();
    ColorRgb radiance;
    double density;

    patch->pointBarycentricMapping(u, v, &point);
    const Vector3Dd patchNormal = patch->getNormal();
    hit.init(patch, &point, &patchNormal, patch->getMaterial());
    Vector3Dd normal = hit.getNormal();
    hit.shadingNormal(&normal, epsilon);
    hit.setNormal(&normal);

    if ( PhotonMap::zeroAlbedo(bsdf, &hit, ScatteringComponent::SCATTERING_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY, epsilon) ) {
        return ColorRgbMutable(0.0, 0.0, 0.0);
    }

    RadiosityReturnOption radiosityReturn = GLOBAL_RADIANCE;

    if ( doingLocalRayCasting ) {
        radiosityReturn = photonMapState.radianceReturn;
    }

    switch ( radiosityReturn ) {
        case GLOBAL_DENSITY:
            radiance = photonMapConfig.map->getDensityColor(hit);
            break;
        case CAUSTIC_DENSITY:
            radiance = photonMapConfig.causticMap->getDensityColor(hit);
            break;
        case IMPORTANCE_C_DENSITY:
            radiance = photonMapConfig.importanceCMap->getDensityColor(hit);
            break;
        case IMPORTANCE_G_DENSITY:
            radiance = photonMapConfig.importanceMap->getDensityColor(hit);
            break;
        case REC_C_DENSITY:
            {
                Vector3Dd nn = hit.getNormal();
                photonMapConfig.importanceCMap->doBalancing(photonMapState.balanceKDTree);
                density = photonMapConfig.importanceCMap->getRequiredDensity(
                        camera, hit.getPoint(), nn);
                hit.setNormal(&nn);
                radiance = PhotonMap::getFalseColor(density, photonMapState);
            }
            break;
        case REC_G_DENSITY:
            photonMapConfig.importanceMap->doBalancing(photonMapState.balanceKDTree);
            density = photonMapConfig.importanceMap->getRequiredDensity(
                    camera, hit.getPoint(), hit.getNormal());
            radiance = PhotonMap::getFalseColor(density, photonMapState);
            break;
        case GLOBAL_RADIANCE:
            radiance = photonMapConfig.map->reconstruct(
                    &hit, dir, bsdf, NULL, bsdf, epsilon);
            break;
        case CAUSTIC_RADIANCE:
            radiance = photonMapConfig.causticMap->reconstruct(
                    &hit, dir, bsdf, NULL, bsdf, epsilon);
            break;
        default:
            radiance = ColorRgb(0.0, 0.0, 0.0);
            Logger::reportMessage("PhotonMapRadianceMethod", Logger::ERROR, "photonMapGetRadiance", "Unknown radiance return");
    }

    return ColorRgbMutable(radiance.getR(), radiance.getG(), radiance.getB());
}

char *
PhotonMapRadianceMethod::getStats() const {
    static char stats[PHOTON_MAP_STRING_LENGTH];
    int statsOffset = 0;

    PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Photon map Statistics:\n\n");
    PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Ray count %lld\n", photonMapState.rayStatistics.getRays());
    PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Time %g\n", photonMapState.cpuSecs);

    if ( photonMapConfig.map ) {
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Global Map: ");
        if ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 ) {
            photonMapConfig.map->getStats(&stats[statsOffset], PHOTON_MAP_STRING_LENGTH - statsOffset);
            while ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 && stats[statsOffset] != '\0' ) {
                statsOffset++;
            }
        }
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "\n");
    }
    if ( photonMapConfig.causticMap ) {
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Caustic Map: ");
        if ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 ) {
            photonMapConfig.causticMap->getStats(&stats[statsOffset], PHOTON_MAP_STRING_LENGTH - statsOffset);
            while ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 && stats[statsOffset] != '\0' ) {
                statsOffset++;
            }
        }
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "\n");
    }
    if ( photonMapConfig.importanceMap ) {
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Global Importance Map: ");
        if ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 ) {
            photonMapConfig.importanceMap->getStats(&stats[statsOffset], PHOTON_MAP_STRING_LENGTH - statsOffset);
            while ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 && stats[statsOffset] != '\0' ) {
                statsOffset++;
            }
        }
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "\n");
    }
    if ( photonMapConfig.importanceCMap ) {
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "Caustic Importance Map: ");
        if ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 ) {
            photonMapConfig.importanceCMap->getStats(&stats[statsOffset], PHOTON_MAP_STRING_LENGTH - statsOffset);
            while ( statsOffset < PHOTON_MAP_STRING_LENGTH - 1 && stats[statsOffset] != '\0' ) {
                statsOffset++;
            }
        }
        PhotonMapRadianceMethod::appendStatsText(stats, &statsOffset, "\n");
    }

    return stats;
}

#endif
