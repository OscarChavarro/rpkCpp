#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterate.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracerCallbackData.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracer.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
#include "vsdk/toolkit/render/sampling/MultipleImportanceSampling.h"

class StochasticPixelCallback : public ScreenPixelCallback {
  private:
    StochasticRaytracerCallbackData *data;
  public:
    explicit StochasticPixelCallback(StochasticRaytracerCallbackData *inData): data(inData) {}
    ColorRgb call(const CameraRaySampler *camera, const SceneQuery *query, SceneQueryWorkspace *workspace,
                  RpkBackground *background, int x, int y) const {
        return StochasticRaytracer::calcPixel(camera, query, workspace, background, x, y, data);
    }
};

char StochasticRaytracer::name[38] = "Stochastic Raytracing & Final Gathers";

StochasticRaytracer::StochasticRaytracer(
    LightList *&inLightList,
    StochasticRayTracingState &inRayTracingState):
    lightList(inLightList),
    rayTracingState(inRayTracingState)
{
}

StochasticRaytracer::~StochasticRaytracer() {
}

void
StochasticRaytracer::defaults() {
    // Defaults are owned by the caller-provided StochasticRayTracingState instance.
}

const char *
StochasticRaytracer::getName() const {
    return name;
}

void
StochasticRaytracer::initialize(const ArrayList<Patch *> *lightPatches) const {
    (void) lightPatches;
}

/**
Raytrace the current scene as seen with the current camera. If fp
is not a NULL pointer, write the ray-traced image to the file
pointed to by 'fp'
*/
void
StochasticRaytracer::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod *radianceMethod,
    ToneMappingContext *toneMapOptions,
    bool smoothShading,
    bool /*backfaceCulling*/,
    double /*epsilon*/) const
{
    if ( toneMapOptions == NULL ) {
        Logger::reportMessage("StochasticRaytracer", Logger::FATAL_ERROR, "StochasticRaytracer::execute", "Tone mapping context not provided");
    }

    const CameraRaySampler raySampler(*scene->camera);
    StochRaytrConfig config(
        &raySampler,
        rayTracingState,
        scene->lightSourcePatchList,
        radianceMethod,
        toneMapOptions,
        lightList); // config filled in by constructor
    StochasticRaytracerCallbackData callbackData(&config, radianceMethod, smoothShading);

    // Frame Coherent sampling : init fixed seed
    if ( rayTracingState.doFrameCoherent ) {
        Rand48::srand48(rayTracingState.baseSeed);
    }

    if ( !rayTracingState.progressiveTracing ) {
        ScreenIterate::sequential(
                &raySampler,
                scene->getSceneQuery(),
                scene->getSceneQueryWorkspace(),
                scene->background,
                StochasticPixelCallback(&callbackData),
                *toneMapOptions);
    } else {
        ScreenIterate::progressive(
                &raySampler,
                scene->getSceneQuery(),
                scene->getSceneQueryWorkspace(),
                scene->background,
                StochasticPixelCallback(&callbackData),
                *toneMapOptions);
    }

    config.screen->render();

    if ( ip ) {
        config.screen->writeFile(ip);
    }

    if ( rayTracingState.lastScreen ) {
        delete rayTracingState.lastScreen;
    }
    rayTracingState.lastScreen = config.screen;
    config.screen = NULL;
}

bool
StochasticRaytracer::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( imageOutputTarget && rayTracingState.lastScreen ) {
        rayTracingState.lastScreen->sync();
        rayTracingState.lastScreen->writeFile(imageOutputTarget);
        return true;
    } else {
        return false;
    }
}

void
StochasticRaytracer::terminate() const {
    if ( rayTracingState.lastScreen ) {
        delete rayTracingState.lastScreen;
    }
    rayTracingState.lastScreen = NULL;
    if ( lightList != NULL ) {
        delete lightList;
        lightList = NULL;
    }
}

 ColorRgb
StochasticRaytracer::stchsRaytrcGetScttrRadn(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground * sceneBackground,
    SimpleRaytracingPathNode *thisNode,
    StochRaytrConfig *config,
    StorageReadout readout,
    RadianceMethod *radianceMethod,
    bool smoothShading,
    double epsilon)
{
    int siCurrent; // What scatter block are we handling
    const ScatterInfo *si;

    SimpleRaytracingPathNode newNode;
    thisNode->attach(&newNode);

    ColorRgb result(0.0, 0.0, 0.0);

    if ( (config->samplerConfig.surfaceSampler == NULL) ||
        (thisNode->getDepth() >= config->samplerConfig.maxDepth) ) {
        // No scattering
        return result;
    }

    if ( (config->siStorage.flags != ScatteringComponent::NONE) &&
        (readout == SCATTER) ) {
        // Do storage components
        si = &config->siStorage;
        siCurrent = -1;
    } else {
        // No direct light using storage components
        si = &config->siOthers[0];
        siCurrent = 0;
    }

    while ( siCurrent < config->siOthersCount ) {
        int numberOfSamples;

        if ( si->DoneSomePreviousBounce(thisNode) ) {
            numberOfSamples = si->nrSamplesAfter;
        } else {
            numberOfSamples = si->nrSamplesBefore;
        } // First bounce of this kind

        // A small optimisation to prevent sampling surface that
        // don't have this scattering component.

        if ( numberOfSamples > 2 ) {
            // Some bigger value may be more efficient
            ColorRgb albedo(0.0, 0.0, 0.0);
            if ( thisNode->useBsdf != NULL ) {
                bool shadingPointOk = false;
                thisNode->hit.shadingPoint(&shadingPointOk, epsilon); // Only whether the shading normal is known matters
                if ( shadingPointOk ) {
                    albedo = thisNode->useBsdf->scatteredPower(si->flags, NULL);
                } else {
                    albedo = ColorRgb(0.0, 0.0, 0.0);
                }
            }
            if ( albedo.average() < epsilon ) {
                // Skip, no contribution anyway
                numberOfSamples = 0;
            }
        }

        // Do we need to compute scattered radiance at all...
        if ((numberOfSamples > 0) && (thisNode->getDepth() + 1 < config->samplerConfig.maxDepth) ) {
            double x1;
            double x2;
            double factor;
            StratifiedSampling2D stratified(numberOfSamples);
            ColorRgb radiance;
            bool doRR = thisNode->getDepth() >= config->samplerConfig.minDepth;

            for ( int i = 0; i < numberOfSamples; i++ ) {
                stratified.sample(&x1, &x2);

                // Surface sampling
                if ( config->samplerConfig.surfaceSampler->sample(
                        camera,
                        sceneQuery,
                        sceneSceneQueryWorkspace,
                        sceneBackground,
                        thisNode->previous(),
                        thisNode,
                        &newNode, x1, x2,
                        epsilon,
                        doRR,
                        si->flags)
                     && ((newNode.getRayType() != ENVIRONMENT) || (config->backgroundIndirect)) ) {
                    if ( newNode.getRayType() != ENVIRONMENT ) {
                        newNode.assignBsdfAndNormal();
                    }

                    // Frame coherent & correlated sampling
                    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                        config->seedConfig.save(newNode.getDepth());
                    }

                    // Get the incoming radiance
                    if ( siCurrent == -1 ) {
                        // Storage bounce
                        radiance = stochasticRaytracerGetRadiance(
                                camera,
                                sceneQuery,
                                sceneSceneQueryWorkspace,
                                sceneBackground,
                                &newNode,
                                config,
                                READ_NOW,
                                numberOfSamples,
                                radianceMethod,
                                smoothShading, epsilon);
                    } else {
                        radiance = stochasticRaytracerGetRadiance(
                                camera,
                                sceneQuery,
                                sceneSceneQueryWorkspace,
                                sceneBackground,
                                &newNode,
                                config,
                                readout,
                                numberOfSamples,
                                radianceMethod,
                                smoothShading, epsilon);
                    }

                    // Frame coherent & correlated sampling
                    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                        config->seedConfig.Restore(newNode.getDepth());
                    }

                    // Collect outgoing radiance
                    factor = newNode.getGeometricFactor() / (newNode.getPdfFromPrev() * numberOfSamples);

                    radiance = ColorRgb(
                        radiance.getR() * ((double)(factor)) * thisNode->getBsdfEval().getR(),
                        radiance.getG() * ((double)(factor)) * thisNode->getBsdfEval().getG(),
                        radiance.getB() * ((double)(factor)) * thisNode->getBsdfEval().getB());
                    result = ColorRgb(
                        result.getR() + radiance.getR(),
                        result.getG() + radiance.getG(),
                        result.getB() + radiance.getB());
                }
            }
        }

        // Next scatter info block
        siCurrent++;
        if ( siCurrent < config->siOthersCount ) {
            si = &config->siOthers[siCurrent];
        }
    }

    thisNode->setNext(NULL);
    return result;
}

 ColorRgb
StochasticRaytracer::srGetDirectRadiance(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *prevNode,
    StochRaytrConfig *config,
    StorageReadout readout,
    double epsilon)
{
    ColorRgb result;
    ColorRgb radiance;
    result = ColorRgb(0.0, 0.0, 0.0);
    Vector3Dd dirEL;

    if ( readout == READ_NOW && config->radMode == STORED_PHOTON_MAP ) {
        // We're reading out D|G, specular not with direct light
        return result;
    }

    NextEventSampler *nes = config->samplerConfig.neSampler;

    // Check if N.E.E. can give a contribution. I.e. not inside
    // a medium or just about to leave to vacuum
    if ( (nes != NULL) &&
        (config->nextEventSamples > 0) &&
        (prevNode->getDepth() + 1 < config->samplerConfig.maxDepth) ) {
        SimpleRaytracingPathNode lightNode;
        double x1;
        double x2;
        double geom;
        double weight;
        double cl;
        double cr;
        double factor;
        double nrs;
        bool lightsToDo = true;

        if ( config->lightMode == ALL_LIGHTS ) {
            lightsToDo = nes->ActivateFirstUnit();
        }


        while ( lightsToDo ) {
            StratifiedSampling2D stratified(config->nextEventSamples);

            for ( int i = 0; i < config->nextEventSamples; i++ ) {
                // Light sampling
                stratified.sample(&x1, &x2);

                if ( config->samplerConfig.neSampler->sample(
                    camera,
                    sceneQuery,
                    sceneSceneQueryWorkspace,
                    sceneBackground,
                    prevNode->previous(),
                    prevNode,
                    &lightNode,
                    x1,
                    x2,
                    epsilon,
                    true,
                    ScatteringComponent::SCATTERING_ALL)
                    && ( RayTools::pathNodesVisible(sceneQuery, sceneSceneQueryWorkspace, prevNode, &lightNode, epsilon) ) ) {
                    // Now connect for all applicable scatter-info's
                    // If no weighting between reflection sampling and
                    // next event estimation were used, only one connect
                    // using the union of different scatter info flags
                    // are necessary (=speedup)
                    int siCurrent;
                    const ScatterInfo *si;

                    if ( (config->siStorage.flags != ScatteringComponent::NONE) && (readout == SCATTER) ) {
                        // Do storage components
                        si = &config->siStorage;
                        siCurrent = -1;
                    } else {
                        // No direct light using storage components
                        si = &config->siOthers[0];
                        siCurrent = 0;
                    }

                    while ( siCurrent < config->siOthersCount ) {
                        bool doSi = true;

                        if ( ((config->reflectionSampling == PHOTON_MAP_SAMPLING)
                            || (config->reflectionSampling == CLASSICAL_SAMPLING))
                            && ( si->flags & ScatteringComponent::SCATTERING_SPECULAR ) ) {
                            // Perfect mirror reflection, no n.e.e.
                            doSi = false;
                        }

                        if ( doSi ) {
                            // Connect using correct flags
                            geom = SamplerConfig::pathNodeConnect(
                                camera,
                            prevNode,
                            &lightNode,
                            &config->samplerConfig,
                            NULL, // No light config
                            CONNECT_EL,
                            epsilon,
                            si->flags,
                            ScatteringComponent::SCATTERING_ALL,
                            &dirEL);

                            // Contribution of this sample (with Multiple Imp. S.)

                            if ( config->reflectionSampling == CLASSICAL_SAMPLING ) {
                                weight = 1.0;
                            } else {
                                // N direct * pdf  for the n.e.e.
                                cl = MultipleImportanceSampling::power(config->nextEventSamples * lightNode.getPdfFromPrev());

                                // N scatter * pdf  for possible scattering
                                if ( si->DoneSomePreviousBounce(prevNode) ) {
                                    nrs = si->nrSamplesAfter;
                                } else {
                                    nrs = si->nrSamplesBefore;
                                }

                                cr = MultipleImportanceSampling::power(nrs * lightNode.getPdfFromNext());

                                // Are we deep enough to do russian roulette
                                if ( lightNode.getDepth() >= config->samplerConfig.minDepth ) {
                                    cr *= MultipleImportanceSampling::power(lightNode.getRrPdfFromNext());
                                }

                                weight = MultipleImportanceSampling::weight(cl, cr);
                            }

                            factor = weight * geom / (lightNode.getPdfFromPrev() *
                                                      config->nextEventSamples);
                            radiance = ColorRgb(
                                prevNode->getBsdfEval().getR() * ((double)(factor)) * lightNode.getBsdfEval().getR(),
                                prevNode->getBsdfEval().getG() * ((double)(factor)) * lightNode.getBsdfEval().getG(),
                                prevNode->getBsdfEval().getB() * ((double)(factor)) * lightNode.getBsdfEval().getB());

                            // Collect outgoing radiance
                            result = ColorRgb(
                                result.getR() + radiance.getR(),
                                result.getG() + radiance.getG(),
                                result.getB() + radiance.getB());
                        } // if not photon map or no caustic path

                        // Next scatter info block
                        siCurrent++;
                        if ( siCurrent < config->siOthersCount ) {
                            si = &config->siOthers[siCurrent];
                        }

                    }
                }
            }

            if ( config->lightMode == ALL_LIGHTS ) {
                lightsToDo = nes->ActivateNextUnit();
            } else {
                lightsToDo = false;
            }
        }
    }
    return result;
}

 ColorRgb
StochasticRaytracer::stochasticRaytracerGetRadiance(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *thisNode,
    StochRaytrConfig *config,
    StorageReadout readout,
    int usedScatterSamples,
    RadianceMethod *radianceMethod,
    bool smoothShading,
    double epsilon)
{
    ColorRgb result;
    ColorRgb radiance;
    int edfFlags = ScatteringComponent::ALL;

    // Handle background
    if ( thisNode->getRayType() == ENVIRONMENT ) {
        // Check for  weighting
        double weight = 1;
        double cr;
        double cl;
        bool doWeight = true;

        if ( thisNode->getDepth() <= 1 ) {   // don't weight direct light
            doWeight = false;
        }

        if ( config->reflectionSampling == CLASSICAL_SAMPLING ) {
            doWeight = false;
        }

        if ( !(config->backgroundSampling) ) {
            doWeight = false;
        }

        if ( doWeight ) {
            cl = config->nextEventSamples *
                 config->samplerConfig.neSampler->evalPDF(camera, thisNode->previous(), thisNode, epsilon);
            cl = MultipleImportanceSampling::power(cl);
            cr = usedScatterSamples * thisNode->getPdfFromPrev();
            cr = MultipleImportanceSampling::power(cr);
            weight = MultipleImportanceSampling::weight(cr, cl);
        }

        Vector3Dd position = thisNode->previous()->hit.getPoint();
        Vector3Dd inDirF = thisNode->getInDirF();
        result = ColorRgb(RpkBackground::backgroundRadiance(sceneBackground, &position, &inDirF, NULL));
        result = ColorRgb(
            result.getR() * ((double)(weight)),
            result.getG() * ((double)(weight)),
            result.getB() * ((double)(weight)));
    } else {
        // Handle non-background
        // The emitting material of the hit, null without material or emission
        const PhongMaterial *thisMaterial = thisNode->hit.getMaterial();
        const PhongMaterial *thisEdf = thisMaterial != NULL && thisMaterial->hasEmission() ? thisMaterial : NULL;

        result = ColorRgb(0.0, 0.0, 0.0);

        // Stored radiance
        if ( (readout == READ_NOW) && (config->siStorage.flags != ScatteringComponent::NONE) ) {
            // Add the stored radiance being emitted from the patch
            if ( radianceMethod->className == PHOTON_MAP ) {
                const PhotonMapRadianceMethod *photonMapMethod = ((const PhotonMapRadianceMethod *)(radianceMethod));
                if ( config->radMode == STORED_PHOTON_MAP ) {
                    // Check if the distance to the previous point is big enough
                    // otherwise we need more scattering...
                    double dist2 = thisNode->hit.getPoint().distanceSquared(thisNode->previous()->hit.getPoint());

                    if ( dist2 > PHOTON_MAP_MIN_DIST2 ) {
                        radiance = photonMapMethod->getNodeGRadiance(thisNode, epsilon);
                        // This does not include Le (self emitted light)
                    } else {
                        radiance = ColorRgb(0.0, 0.0, 0.0);
                        readout = SCATTER; // This ensures extra scattering, direct light and c-map
                    }
                } else {
                    radiance = photonMapMethod->getNodeGRadiance(thisNode, epsilon);
                    // This does not include Le (self emitted light)
                }
            } else {
                // Other radiosity method
                double u;
                double v;

                // (u, v) coordinates of intersection point
                Vector3Dd position = thisNode->hit.getPoint();
                thisNode->hit.getPatch()->uv(&position, &u, &v);

                radiance = radianceMethod->getRadiance(
                    camera, thisNode->hit.getPatch(), u, v, thisNode->getInDirF(), smoothShading, epsilon);

                // This includes Le diffuse, subtraction first and handle total emitted later (possibly weighted)
                // -- Interface mechanism needed to determine what a
                // -- radiance method does...
                ColorRgb diffEmit;

                if ( thisEdf == NULL ) {
                    diffEmit = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    bool shadingPointOk = false;
                    SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
                    if ( !shadingPointOk ) {
                        diffEmit = ColorRgb(0.0, 0.0, 0.0);
                    } else {
                    diffEmit = thisEdf->emissionEvaluate(&thisShadingPoint, thisNode->getInDirF(), ScatteringComponent::REFLECTION_DIFFUSE, NULL);
                    }
                }

                radiance = ColorRgb(
                    radiance.getR() - diffEmit.getR(),
                    radiance.getG() - diffEmit.getG(),
                    radiance.getB() - diffEmit.getB());
            }

            result = ColorRgb(
                result.getR() + radiance.getR(),
                result.getG() + radiance.getG(),
                result.getB() + radiance.getB());

        } // Done: Stored radiance, no self emitted light included!

        // Stored caustic maps
        if ( (config->radMode == STORED_PHOTON_MAP) && readout == SCATTER ) {
            const PhotonMapRadianceMethod *photonMapMethod = ((const PhotonMapRadianceMethod *)(radianceMethod));
            radiance = photonMapMethod->getNodeCRadiance(thisNode, epsilon);
            result = ColorRgb(
                result.getR() + radiance.getR(),
                result.getG() + radiance.getG(),
                result.getB() + radiance.getB());
        }

        radiance = srGetDirectRadiance(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, config, readout, epsilon);
        result = ColorRgb(
            result.getR() + radiance.getR(),
            result.getG() + radiance.getG(),
            result.getB() + radiance.getB());

        // Scattered light
        radiance = stchsRaytrcGetScttrRadn(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                thisNode,
                config,
                readout,
                radianceMethod,
                smoothShading, epsilon);
        result = ColorRgb(
            result.getR() + radiance.getR(),
            result.getG() + radiance.getG(),
            result.getB() + radiance.getB());

        // Emitted Light
        if ( config->radMode == STORED_PHOTON_MAP
            && radianceMethod->className == PHOTON_MAP
            && (readout == READ_NOW)
            && !(config->siStorage.DoneThisBounce(thisNode->previous())) ) {
            // Check if Le would contribute to a caustic
            // Caustic contribution: (E...(D|G)...?L) with ? some specular bounce
            edfFlags = 0;
        }

        if ( (thisEdf != NULL) && (edfFlags != 0) ) {
            double weight;
            double cr;
            double cl;
            ColorRgb col;
            bool doWeight = true;

            if ( thisNode->getDepth() <= 1 ) {
                doWeight = false;
            }

            if ( config->reflectionSampling == CLASSICAL_SAMPLING ) {
                doWeight = false;
            }

            if ( config->reflectionSampling == PHOTON_MAP_SAMPLING
              && thisNode->getDepth() > 1
              && ( thisNode->previous()->getUsedComponents() & ScatteringComponent::SCATTERING_SPECULAR) ) {
                // Perfect Specular scatter, no weighting
                doWeight = false;
            }

            if ( doWeight ) {
                cl = config->nextEventSamples *
                     config->samplerConfig.neSampler->evalPDF(camera, thisNode->previous(), thisNode, epsilon);
                cl = MultipleImportanceSampling::power(cl);
                cr = usedScatterSamples * thisNode->getPdfFromPrev();
                cr = MultipleImportanceSampling::power(cr);

                weight = MultipleImportanceSampling::weight(cr, cl);
            } else {
                // We don't do N.E.E. from the eye !
                weight = 1;
            }

            if ( thisEdf == NULL ) {
                col = ColorRgb(0.0, 0.0, 0.0);
            } else {
                bool shadingPointOk = false;
                SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
                if ( !shadingPointOk ) {
                    col = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    col = thisEdf->emissionEvaluate(&thisShadingPoint, thisNode->getInDirF(), edfFlags, NULL);
                }

            }

            result = ColorRgb(
                result.getR() + ((double)(weight)) * col.getR(),
                result.getG() + ((double)(weight)) * col.getG(),
                result.getB() + ((double)(weight)) * col.getB());
        }
    }

    return result;
}

ColorRgb
StochasticRaytracer::calcPixel(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    int nx,
    int ny,
    StochasticRaytracerCallbackData *callbackData)
{
    StochRaytrConfig *config = callbackData->config;
    RadianceMethod *radianceMethod = callbackData->radianceMethod;
    bool smoothShading = callbackData->smoothShading;
    SimpleRaytracingPathNode eyeNode;
    SimpleRaytracingPathNode pixelNode;
    double x1;
    double x2;
    ColorRgb col;
    ColorRgb result;
    StratifiedSampling2D stratified(config->samplesPerPixel);

    result = ColorRgb(0.0, 0.0, 0.0);

    // Frame coherent & correlated sampling
    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
        if ( config->doCorrelatedSampling ) {
            // Correlated : start each pixel with same seed
            Rand48::srand48(config->baseSeed);
        }
        Rand48::drand48(); // (randomize seed, gives new seed for uncorrelated sampling)
        config->seedConfig.save(0);
    }

    // Calc pixel data

    // Sample eye node
    config->samplerConfig.pointSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, NULL, NULL, &eyeNode, 0, 0, Numeric::EPSILON);
    ((PixelSampler *)(config->samplerConfig.dirSampler))->SetPixel(camera, nx, ny, NULL);

    eyeNode.attach(&pixelNode);

    // Stratified sampling of the pixel
    for ( int i = 0; i < config->samplesPerPixel; i++ ) {
        stratified.sample(&x1, &x2);

        if ( config->samplerConfig.dirSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, NULL, &eyeNode, &pixelNode, x1, x2, Numeric::EPSILON)
             && ((pixelNode.getRayType() != ENVIRONMENT) || (config->backgroundDirect)) ) {
            pixelNode.assignBsdfAndNormal();

            // Frame coherent & correlated sampling
            if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                config->seedConfig.save(pixelNode.getDepth());
            }

            col = stochasticRaytracerGetRadiance(
                    camera,
                    sceneQuery,
                    sceneSceneQueryWorkspace,
                    sceneBackground,
                    &pixelNode,
                    config,
                    config->initialReadout,
                    config->samplesPerPixel,
                    radianceMethod,
                    smoothShading,
                    Numeric::EPSILON);

            // Frame coherent & correlated sampling
            if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                config->seedConfig.Restore(pixelNode.getDepth());
            }

            // col represents the radiance reflected towards the eye
            // in the pixel sampled point.

            // Account for the eye sampling
            // -- Not needed yet ...

            // Account for pixel sampling
            col = ColorRgb(
                col.getR() * ((double)(pixelNode.getGeometricFactor() / pixelNode.getPdfFromPrev())),
                col.getG() * ((double)(pixelNode.getGeometricFactor() / pixelNode.getPdfFromPrev())),
                col.getB() * ((double)(pixelNode.getGeometricFactor() / pixelNode.getPdfFromPrev())));
            result = ColorRgb(
                result.getR() + col.getR(),
                result.getG() + col.getG(),
                result.getB() + col.getB());
        }
    }

    // We have now the FLUX for the pixel (x N), convert it to radiance
    double factor = (ScreenBuffer::computeFluxToRadFactor(camera, nx, ny, Numeric::EPSILON) / ((double)(config->samplesPerPixel)));

    result = ColorRgb(
        result.getR() * ((double)(factor)),
        result.getG() * ((double)(factor)),
        result.getB() * ((double)(factor)));
    config->screen->add(nx, ny, result);

    // Frame coherent & correlated sampling
    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
        config->seedConfig.Restore(0);
    }

    return result;
}

#endif
