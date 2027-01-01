#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterate.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracerCallbackData.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracer.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
#include "vsdk/toolkit/render/sampling/MultipleImportanceSampling.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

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
StochasticRaytracer::initialize(const java::ArrayList<Patch *> *lightPatches) const {
    (void) lightPatches;
}

// Each worker has its own samplers, light list and traversal workspace.
// Workers write disjoint rows of radiance. Only the caller touches the screen.
class StochasticRaytracer::FinalTraceWorker final : public java::Runnable {
  private:
    Scene *scene;
    ColorRgb *pixels;
    int firstRow;
    int rowStride;
    RenderRayStatistics rayStatistics;
    bool finished = false;
    LightList *lights = nullptr;
    CameraRaySampler raySampler;
    StochasticRaytracingConfiguration config;
    StochasticRaytracerCallbackData callback;

  public:
    FinalTraceWorker(Scene *inScene, RadianceMethod *radianceMethod, ToneMappingContext *toneMapOptions,
        bool smoothShading, StochasticRayTracingState &state,
        ColorRgb *inPixels, int inFirstRow, int inRowStride):
        scene(inScene), pixels(inPixels), firstRow(inFirstRow), rowStride(inRowStride),
        raySampler(*inScene->camera),
        config(&raySampler, state, scene->lightSourcePatchList, radianceMethod, toneMapOptions, lights, false),
        callback{&config, radianceMethod, smoothShading} {
    }

    ~FinalTraceWorker() {
        delete lights;
    }

    void run() override {
        const SceneQuery *query = scene->getSceneQuery();
        SceneQueryWorkspace workspace(*query);
        workspace.setRayStatistics(&rayStatistics);
        const int width = static_cast<int>(scene->camera->getViewportXSize());
        SplitMix64Sequence sampleSequence;
        config.sampleSequence = &sampleSequence;
        for ( int y = firstRow; y < static_cast<int>(scene->camera->getViewportYSize()); y += rowStride ) {
            for ( int x = 0; x < width; ++x ) {
                const int pixel = y * width + x;
                sampleSequence.startSequence(static_cast<unsigned>(pixel) ^ static_cast<unsigned>(config.baseSeed));
                pixels[pixel] = calcPixel(&raySampler, query, &workspace, scene->background, x, y, &callback);
            }
        }
        config.sampleSequence = nullptr;
        finished = true;
    }

    const RenderRayStatistics &getRayStatistics() const { return rayStatistics; }
    bool hasFinished() const { return finished; }
};

void
StochasticRaytracer::traceRandomWalkInParallel(Scene *scene, RadianceMethod *radianceMethod,
    bool smoothShading, StochasticRaytracingConfiguration &config) const {
    const int width = static_cast<int>(scene->camera->getViewportXSize());
    const int height = static_cast<int>(scene->camera->getViewportYSize());
    const int workers = rayTracingState.randomWalkFinalThreads < height
        ? rayTracingState.randomWalkFinalThreads : height;
    RenderRayStatistics &stats = rayTracingState.rayStatistics;
    stats.clear();
    // Resolve the shared statistics setting before any traversal can read it.
    RaytraceStatistics::isEnabled();
    java::System::err.printf("Tracing Random Walk final image with %d workers\n", workers);

    const long pixelCount = static_cast<long>(width) * height;
    ColorRgb *pixels = new ColorRgb[pixelCount];
    FinalTraceWorker **tasks = new FinalTraceWorker *[workers];
    java::Thread **threads = new java::Thread *[workers];
    for ( int i = 0; i < workers; ++i ) {
        tasks[i] = new FinalTraceWorker(scene, radianceMethod, config.toneMapOptions,
            smoothShading, rayTracingState, pixels, i, workers);
        threads[i] = new java::Thread(tasks[i]);
    }
    for ( int i = 0; i < workers; ++i ) {
        threads[i]->start();
    }
    for ( int i = 0; i < workers; ++i ) {
        threads[i]->join();
        // Thread::start can fail to start the worker. Finish its rows here.
        if ( !tasks[i]->hasFinished() ) {
            tasks[i]->run();
        }
        stats.add(tasks[i]->getRayStatistics());
        delete threads[i];
        delete tasks[i];
    }
    delete[] threads;
    delete[] tasks;

    for ( int y = 0; y < height; ++y ) {
        for ( int x = 0; x < width; ++x ) {
            config.screen->add(x, y, pixels[static_cast<long>(y) * width + x]);
        }
    }
    delete[] pixels;
}

/**
Raytrace the current scene as seen with the current camera. If fp
is not a nullptr pointer, write the ray-traced image to the file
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
    if ( toneMapOptions == nullptr ) {
        Logger::reportMessage("StochasticRaytracer", Logger::FATAL_ERROR, "StochasticRaytracer::execute", "Tone mapping context not provided");
    }

    const CameraRaySampler raySampler(*scene->camera);
    StochasticRaytracingConfiguration config(
        &raySampler,
        rayTracingState,
        scene->lightSourcePatchList,
        radianceMethod,
        toneMapOptions,
        lightList); // config filled in by constructor
    StochasticRaytracerCallbackData callbackData = {
        &config,
        radianceMethod,
        smoothShading
    };

    // Frame Coherent sampling : init fixed seed
    if ( rayTracingState.doFrameCoherent ) {
        Rand48::srand48(rayTracingState.baseSeed);
    }

    const bool parallelRequested = radianceMethod != nullptr && radianceMethod->className == RANDOM_WALK
        && rayTracingState.randomWalkFinalThreads > 1;
    const bool parallelSupported = rayTracingState.radMode == RayTracingRadMode::STORED_NONE
        && rayTracingState.reflectionSampling == RayTracingSamplingMode::BRDF_SAMPLING
        && !rayTracingState.doFrameCoherent && !rayTracingState.doCorrelatedSampling;
    if ( parallelRequested && !parallelSupported ) {
        Logger::reportMessage("StochasticRaytracer", Logger::WARNING, "execute",
            "Random Walk parallel final tracing requires BRDF sampling without stored radiance, "
            "or coherent or correlated sampling; tracing serially");
    }

    RayTracingTime tracingTime;
    tracingTime.begin();
    if ( parallelRequested && parallelSupported ) {
        traceRandomWalkInParallel(scene, radianceMethod, smoothShading, config);
    } else if ( !rayTracingState.progressiveTracing ) {
        ScreenIterate::sequential(
                &raySampler,
                scene->getSceneQuery(),
                scene->getSceneQueryWorkspace(),
                scene->background,
                StochasticRaytracer::calcPixel,
                &callbackData,
                *toneMapOptions);
    } else {
        ScreenIterate::progressive(
                &raySampler,
                scene->getSceneQuery(),
                scene->getSceneQueryWorkspace(),
                scene->background,
                StochasticRaytracer::calcPixel,
                &callbackData,
                *toneMapOptions);
    }
    tracingTime.end();
    tracingTime.print(getName());

    config.screen->render();

    if ( ip ) {
        config.screen->writeFile(ip);
    }

    if ( rayTracingState.lastScreen ) {
        delete rayTracingState.lastScreen;
    }
    rayTracingState.lastScreen = config.screen;
    config.screen = nullptr;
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
    rayTracingState.lastScreen = nullptr;
    if ( lightList != nullptr ) {
        delete lightList;
        lightList = nullptr;
    }
}

ColorRgb
StochasticRaytracer::stochasticRaytracerGetScatteredRadiance(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground * sceneBackground,
    SimpleRaytracingPathNode *thisNode,
    StochasticRaytracingConfiguration *config,
    StorageReadout readout,
    RadianceMethod *radianceMethod,
    bool smoothShading,
    double epsilon)
{
    int siCurrent; // What scatter block are we handling
    const ScatterInfo *si;

    SimpleRaytracingPathNode newNode;
    thisNode->attach(&newNode);

    double resultR = 0.0;
    double resultG = 0.0;
    double resultB = 0.0;

    if ( (config->samplerConfig.surfaceSampler == nullptr) ||
        (thisNode->getDepth() >= config->samplerConfig.maxDepth) ) {
        // No scattering
        return ColorRgb(resultR, resultG, resultB);
    }

    if ( (config->siStorage.flags != ScatteringComponent::NONE) &&
        (readout == StorageReadout::SCATTER) ) {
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
            if ( thisNode->useBsdf != nullptr ) {
                bool shadingPointOk = false;
                thisNode->hit.shadingPoint(&shadingPointOk, epsilon); // Only whether the shading normal is known matters
                if ( shadingPointOk ) {
                    albedo = thisNode->useBsdf->scatteredPower(si->flags, nullptr);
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
            double radianceR = 0.0;
            double radianceG = 0.0;
            double radianceB = 0.0;
            bool doRR = thisNode->getDepth() >= config->samplerConfig.minDepth;

            for ( int i = 0; i < numberOfSamples; i++ ) {
                stratified.sample(&x1, &x2, config->sampleSequence);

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
                     && ((newNode.getRayType() != PathRayType::ENVIRONMENT) || (config->backgroundIndirect)) ) {
                    if ( newNode.getRayType() != PathRayType::ENVIRONMENT ) {
                        newNode.assignBsdfAndNormal();
                    }

                    // Frame coherent & correlated sampling
                    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                        config->seedConfig.save(newNode.getDepth());
                    }

                    // Get the incoming radiance
                    if ( siCurrent == -1 ) {
                        // Storage bounce
                        const ColorRgb radiance = stochasticRaytracerGetRadiance(
                                camera,
                                sceneQuery,
                                sceneSceneQueryWorkspace,
                                sceneBackground,
                                &newNode,
                                config,
                                StorageReadout::READ_NOW,
                                numberOfSamples,
                                radianceMethod,
                                smoothShading,
                                epsilon);
                        radianceR = radiance.getR();
                        radianceG = radiance.getG();
                        radianceB = radiance.getB();
                    } else {
                        const ColorRgb radiance = stochasticRaytracerGetRadiance(
                                camera,
                                sceneQuery,
                                sceneSceneQueryWorkspace,
                                sceneBackground,
                                &newNode,
                                config,
                                readout,
                                numberOfSamples,
                                radianceMethod,
                                smoothShading,
                                epsilon);
                        radianceR = radiance.getR();
                        radianceG = radiance.getG();
                        radianceB = radiance.getB();
                    }

                    // Frame coherent & correlated sampling
                    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                        config->seedConfig.Restore(newNode.getDepth());
                    }

                    // Collect outgoing radiance
                    factor = newNode.getGeometricFactor() / (newNode.getPdfFromPrev() * numberOfSamples);

                    const double scale = static_cast<double>(factor);
                    radianceR = radianceR * scale * thisNode->getBsdfEval().getR();
                    radianceG = radianceG * scale * thisNode->getBsdfEval().getG();
                    radianceB = radianceB * scale * thisNode->getBsdfEval().getB();
                    resultR = radianceR + resultR;
                    resultG = radianceG + resultG;
                    resultB = radianceB + resultB;
                }
            }
        }

        // Next scatter info block
        siCurrent++;
        if ( siCurrent < config->siOthersCount ) {
            si = &config->siOthers[siCurrent];
        }
    }

    thisNode->setNext(nullptr);
    return ColorRgb(resultR, resultG, resultB);
}

ColorRgb
StochasticRaytracer::srGetDirectRadiance(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *prevNode,
    StochasticRaytracingConfiguration *config,
    StorageReadout readout,
    double epsilon)
{
    ColorRgb result(0.0, 0.0, 0.0);
    Vector3Dd dirEL;

    if ( readout == StorageReadout::READ_NOW && config->radMode == RayTracingRadMode::STORED_PHOTON_MAP ) {
        // We're reading out D|G, specular not with direct light
        return result;
    }

    NextEventSampler *nes = config->samplerConfig.neSampler;

    // Check if N.E.E. can give a contribution. I.e. not inside
    // a medium or just about to leave to vacuum
    if ( (nes != nullptr) &&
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

        if ( config->lightMode == RayTracingLightMode::ALL_LIGHTS ) {
            lightsToDo = nes->ActivateFirstUnit();
        }


        while ( lightsToDo ) {
            StratifiedSampling2D stratified(config->nextEventSamples);

            for ( int i = 0; i < config->nextEventSamples; i++ ) {
                // Light sampling
                stratified.sample(&x1, &x2, config->sampleSequence);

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

                    if ( (config->siStorage.flags != ScatteringComponent::NONE) && (readout == StorageReadout::SCATTER) ) {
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

                        if ( ((config->reflectionSampling == RayTracingSamplingMode::PHOTON_MAP_SAMPLING)
                            || (config->reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING))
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
                            nullptr, // No light config
                            CONNECT_EL,
                            epsilon,
                            si->flags,
                            ScatteringComponent::SCATTERING_ALL,
                            &dirEL);

                            // Contribution of this sample (with Multiple Imp. S.)

                            if ( config->reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING ) {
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
                            const ColorRgb radiance = prevNode->getBsdfEval().multiply(static_cast<double>(factor)).multiply(lightNode.getBsdfEval());

                            // Collect outgoing radiance
                            result = result.add(radiance);
                        } // if not photon map or no caustic path

                        // Next scatter info block
                        siCurrent++;
                        if ( siCurrent < config->siOthersCount ) {
                            si = &config->siOthers[siCurrent];
                        }

                    }
                }
            }

            if ( config->lightMode == RayTracingLightMode::ALL_LIGHTS ) {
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
    StochasticRaytracingConfiguration *config,
    StorageReadout readout,
    int usedScatterSamples,
    RadianceMethod *radianceMethod,
    bool smoothShading,
    double epsilon)
{
    ColorRgb result(0.0, 0.0, 0.0);
    ColorRgb radiance(0.0, 0.0, 0.0);
    int edfFlags = ScatteringComponent::ALL;

    // Handle background
    if ( thisNode->getRayType() == PathRayType::ENVIRONMENT ) {
        // Check for  weighting
        double weight = 1;
        double cr;
        double cl;
        bool doWeight = true;

        if ( thisNode->getDepth() <= 1 ) {   // don't weight direct light
            doWeight = false;
        }

        if ( config->reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING ) {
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
        result = RpkBackground::backgroundRadiance(sceneBackground, &position, &inDirF, nullptr);

        result = result.multiply(static_cast<double>(weight));
    } else {
        // Handle non-background
        // The emitting material of the hit, null without material or emission
        const PhongMaterial *thisMaterial = thisNode->hit.getMaterial();
        const PhongMaterial *thisEdf = thisMaterial != nullptr && thisMaterial->hasEmission() ? thisMaterial : nullptr;

        result = ColorRgb(0.0, 0.0, 0.0);

        // Stored radiance
        if ( (readout == StorageReadout::READ_NOW) && (config->siStorage.flags != ScatteringComponent::NONE) ) {
            // Add the stored radiance being emitted from the patch
            if ( radianceMethod->className == PHOTON_MAP ) {
                const PhotonMapRadianceMethod *photonMapMethod = static_cast<const PhotonMapRadianceMethod *>(radianceMethod);
                if ( config->radMode == RayTracingRadMode::STORED_PHOTON_MAP ) {
                    // Check if the distance to the previous point is big enough
                    // otherwise we need more scattering...
                    double dist2 = thisNode->hit.getPoint().distanceSquared(thisNode->previous()->hit.getPoint());

                    if ( dist2 > PHOTON_MAP_MIN_DIST2 ) {
                        radiance = photonMapMethod->getNodeGRadiance(thisNode, epsilon);
                        // This does not include Le (self emitted light)
                    } else {
                        radiance = ColorRgb(0.0, 0.0, 0.0);
                        readout = StorageReadout::SCATTER; // This ensures extra scattering, direct light and c-map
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
                ColorRgb diffEmit(0.0, 0.0, 0.0);

                if ( thisEdf == nullptr ) {
                    diffEmit = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    bool shadingPointOk = false;
                    SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
                    if ( !shadingPointOk ) {
                        diffEmit = ColorRgb(0.0, 0.0, 0.0);
                    } else {
                    diffEmit = thisEdf->emissionEvaluate(&thisShadingPoint, thisNode->getInDirF(), ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
                    }
                }

                radiance = radiance.subtract(diffEmit);
            }

            result = result.add(radiance);

        } // Done: Stored radiance, no self emitted light included!

        // Stored caustic maps
        if ( (config->radMode == RayTracingRadMode::STORED_PHOTON_MAP) && readout == StorageReadout::SCATTER ) {
            const PhotonMapRadianceMethod *photonMapMethod = static_cast<const PhotonMapRadianceMethod *>(radianceMethod);
            radiance = photonMapMethod->getNodeCRadiance(thisNode, epsilon);
            result = result.add(radiance);
        }

        radiance = srGetDirectRadiance(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, config, readout, epsilon);
        result = result.add(radiance);

        // Scattered light
        radiance = stochasticRaytracerGetScatteredRadiance(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                thisNode,
                config,
                readout,
                radianceMethod,
                smoothShading,
                epsilon);
        result = result.add(radiance);

        // Emitted Light
        if ( config->radMode == RayTracingRadMode::STORED_PHOTON_MAP
            && radianceMethod->className == PHOTON_MAP
            && (readout == StorageReadout::READ_NOW)
            && !(config->siStorage.DoneThisBounce(thisNode->previous())) ) {
            // Check if Le would contribute to a caustic
            // Caustic contribution: (E...(D|G)...?L) with ? some specular bounce
            edfFlags = 0;
        }

        if ( (thisEdf != nullptr) && (edfFlags != 0) ) {
            double weight;
            double cr;
            double cl;
            ColorRgb col(0.0, 0.0, 0.0);
            bool doWeight = true;

            if ( thisNode->getDepth() <= 1 ) {
                doWeight = false;
            }

            if ( config->reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING ) {
                doWeight = false;
            }

            if ( config->reflectionSampling == RayTracingSamplingMode::PHOTON_MAP_SAMPLING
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

            if ( thisEdf == nullptr ) {
                col = ColorRgb(0.0, 0.0, 0.0);
            } else {
                bool shadingPointOk = false;
                SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
                if ( !shadingPointOk ) {
                    col = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    col = thisEdf->emissionEvaluate(&thisShadingPoint, thisNode->getInDirF(), edfFlags, nullptr);
                }
            }

            result = result.addScaled(static_cast<double>(weight), col);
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
    StochasticRaytracingConfiguration *config = callbackData->config;
    RadianceMethod *radianceMethod = callbackData->radianceMethod;
    bool smoothShading = callbackData->smoothShading;
    SimpleRaytracingPathNode eyeNode;
    SimpleRaytracingPathNode pixelNode;
    double x1;
    double x2;
    double resultR = 0.0;
    double resultG = 0.0;
    double resultB = 0.0;
    StratifiedSampling2D stratified(config->samplesPerPixel);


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
    config->samplerConfig.pointSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nullptr, nullptr, &eyeNode, 0, 0, Numeric::EPSILON);
    static_cast<PixelSampler *>(config->samplerConfig.dirSampler)->SetPixel(camera, nx, ny, nullptr);

    eyeNode.attach(&pixelNode);

    // Stratified sampling of the pixel
    for ( int i = 0; i < config->samplesPerPixel; i++ ) {
        stratified.sample(&x1, &x2, config->sampleSequence);

        if ( config->samplerConfig.dirSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nullptr, &eyeNode, &pixelNode, x1, x2, Numeric::EPSILON)
             && ((pixelNode.getRayType() != PathRayType::ENVIRONMENT) || (config->backgroundDirect)) ) {
            pixelNode.assignBsdfAndNormal();

            // Frame coherent & correlated sampling
            if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
                config->seedConfig.save(pixelNode.getDepth());
            }

            const ColorRgb col = stochasticRaytracerGetRadiance(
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
            const double scale = static_cast<double>(pixelNode.getGeometricFactor() / pixelNode.getPdfFromPrev());
            resultR = col.getR() * scale + resultR;
            resultG = col.getG() * scale + resultG;
            resultB = col.getB() * scale + resultB;
        }
    }

    // We have now the FLUX for the pixel (x N), convert it to radiance
    double factor = (ScreenBuffer::computeFluxToRadFactor(camera, nx, ny, Numeric::EPSILON) / static_cast<double>(config->samplesPerPixel));

    resultR *= static_cast<double>(factor);
    resultG *= static_cast<double>(factor);
    resultB *= static_cast<double>(factor);
    const ColorRgb result(resultR, resultG, resultB);
    if ( config->screen != nullptr ) {
        config->screen->add(nx, ny, result);
    }

    // Frame coherent & correlated sampling
    if ( config->doFrameCoherent || config->doCorrelatedSampling ) {
        config->seedConfig.Restore(0);
    }

    return result;
}

#endif
