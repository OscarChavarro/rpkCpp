#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "java/lang/System.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/EyeSampler.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightSampler.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightDirSampler.h"
#include "vsdk/toolkit/raycasting/raytracing/BsdfSampler.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterate.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracer.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

char BidirectionalPathRaytracer::name[27] = "Bidirectional Path Tracing";

BidirectionalPathRaytracer::BidirectionalPathRaytracer(
    BidirectionalPathTracingState &inBidirectionalPathState,
    LightList *&inLightList):
    bidirectionalPathState(inBidirectionalPathState),
    lightList(inLightList)
{
}

BidirectionalPathRaytracer::~BidirectionalPathRaytracer() {
}

void
BidirectionalPathRaytracer::defaults() {
    // Defaults are owned by the caller-provided BidirectionalPathTracingState instance.
}

const char *
BidirectionalPathRaytracer::getName() const {
    return name;
}

void
BidirectionalPathRaytracer::initialize(const java::ArrayList<Patch *> *lightPatches) const {
    // mainInitApplication the light list
    if ( lightList ) {
        delete lightList;
    }
    lightList = new LightList(lightPatches);
}

/**
Raytrace the current scene as seen with the current camera. If fp
is not a nullptr pointer, write the ray traced image to the file
pointed to by 'fp'
*/
void
BidirectionalPathRaytracer::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod *radianceMethod,
    ToneMappingContext *toneMapOptions,
    bool smoothShading,
    bool /*backfaceCulling*/,
    double epsilon) const
{
    // Install the samplers to be used in the state
    BidirectionalPathTracingConfiguration config;
    config.toneMapOptions = toneMapOptions;
    if ( config.toneMapOptions == nullptr ) {
        Logger::reportMessage("BidirectionalPathRaytracer", Logger::FATAL_ERROR, "BidirectionalPathRaytracer::execute", "Tone mapping context not provided");
    }

    // Copy base config (so that rendering is independent of GUI)
    config.baseConfig = new BidirectionalPathRaytracerConfig;
    *(config.baseConfig) = bidirectionalPathState.baseConfig;
    config.baseConfig->totalSamples =
            bidirectionalPathState.baseConfig.samplesPerPixel * static_cast<int>(scene->camera->getViewportXSize()) * static_cast<int>(scene->camera->getViewportYSize());

    config.dBuffer = nullptr;

    // Eye and light path sampling config
    config.eyeConfig.pointSampler = new EyeSampler;
    config.eyeConfig.dirSampler = new PixelSampler;
    config.eyeConfig.surfaceSampler = new BsdfSampler;
    config.eyeConfig.surfaceSampler->SetComputeFromNextPdf(true);
    config.eyeConfig.surfaceSampler->SetComputeBsdfComponents(bidirectionalPathState.baseConfig.useSpars);

    if ( bidirectionalPathState.baseConfig.sampleImportantLights ) {
        config.eyeConfig.neSampler = new ImportantLightSampler(lightList);
    } else {
        config.eyeConfig.neSampler = new UniformLightSampler(lightList);
    }

    config.eyeConfig.minDepth = bidirectionalPathState.baseConfig.minimumPathDepth;

    if ( bidirectionalPathState.baseConfig.maximumEyePathDepth < 1 ) {
        java::System::err.printf("Maximum Eye Path Length too small (<1), using 1\n");
        config.eyeConfig.maxDepth = 1;
    } else {
        config.eyeConfig.maxDepth = bidirectionalPathState.baseConfig.maximumEyePathDepth;
    }

    config.lightConfig.pointSampler = new UniformLightSampler(lightList);
    config.lightConfig.dirSampler = new LightDirSampler;
    config.lightConfig.surfaceSampler = new BsdfSampler;
    config.lightConfig.surfaceSampler->SetComputeFromNextPdf(true);
    config.lightConfig.surfaceSampler->SetComputeBsdfComponents(bidirectionalPathState.baseConfig.useSpars);

    config.lightConfig.minDepth = bidirectionalPathState.baseConfig.minimumPathDepth;
    config.lightConfig.maxDepth = bidirectionalPathState.baseConfig.maximumLightPathDepth;
    config.lightConfig.neSampler = nullptr; // eyeSampler ?

    const CameraRaySampler raySampler(*scene->camera);
    config.screen = new ScreenBuffer(nullptr, &raySampler, config.toneMapOptions);
    config.screen->setFactor(1.0); // We're storing plain radiance

    config.eyePath = nullptr;
    config.lightPath = nullptr;

    // SPaR configuration

    LeSpar *leSpar = nullptr;
    LDSpar *ldSpar = nullptr;

    if ( bidirectionalPathState.baseConfig.useSpars ) {
        SparConfig *sc = &config.sparConfig;

        sc->baseConfig = config.baseConfig; // Share base config options

        config.sparList = new SparList;

        leSpar = new LeSpar;
        ldSpar = new LDSpar;

        sc->leSpar = leSpar;
        sc->ldSpar = ldSpar;
        sc->radianceMethod = radianceMethod;
        sc->camera = &raySampler;
        sc->smoothShading = smoothShading;
        sc->epsilon = epsilon;

        leSpar->init(sc, radianceMethod);
        ldSpar->init(sc, radianceMethod);

        config.sparList->addFirst(leSpar);
        config.sparList->addFirst(ldSpar);
    }

    // With subsequent images, their export is inside the interval
    RayTracingTime tracingTime;
    tracingTime.begin();
    if ( bidirectionalPathState.saveSubsequentImages ) {
        doBptAndSubsequentImages(&raySampler, scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->background, &config);
    } else if ( config.baseConfig->doDensityEstimation ) {
        doBptDensityEstimation(&raySampler, scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->background, &config, epsilon);
    } else if ( !bidirectionalPathState.baseConfig.progressiveTracing ) {
        ScreenIterate::sequential(
                &raySampler,
                scene->getSceneQuery(),
                scene->getSceneQueryWorkspace(),
                scene->background,
                BidirectionalPathRaytracer::bpCalcPixel,
                &config,
                *config.toneMapOptions);
    } else {
        ScreenIterate::progressive(
                &raySampler,
                scene->getSceneQuery(),
                scene->getSceneQueryWorkspace(),
                scene->background,
                BidirectionalPathRaytracer::bpCalcPixel,
                &config,
                *config.toneMapOptions);
    }
    tracingTime.end();
    tracingTime.print(getName());

    config.screen->render();

    if ( ip ) {
        config.screen->writeFile(ip);
    }

    if ( bidirectionalPathState.lastScreen ) {
        delete bidirectionalPathState.lastScreen;
    }
    bidirectionalPathState.lastScreen = config.screen;

    if ( bidirectionalPathState.baseConfig.useSpars ) {
        delete config.sparList;
        delete leSpar;
        delete ldSpar;
    }

    delete config.eyeConfig.pointSampler;
    delete config.eyeConfig.dirSampler;
    delete config.eyeConfig.surfaceSampler;
    delete config.eyeConfig.neSampler;
    delete config.lightConfig.pointSampler;
    delete config.lightConfig.dirSampler;
    delete config.lightConfig.surfaceSampler;

    if ( config.dBuffer ) {
        delete config.dBuffer;
        config.dBuffer = nullptr;
    }

    delete config.baseConfig;
}

bool
BidirectionalPathRaytracer::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( imageOutputTarget && bidirectionalPathState.lastScreen ) {
        bidirectionalPathState.lastScreen->sync();
        bidirectionalPathState.lastScreen->writeFile(imageOutputTarget);
        return true;
    } else {
        return false;
    }
}

void
BidirectionalPathRaytracer::terminate() const {
    if ( bidirectionalPathState.lastScreen ) {
        delete bidirectionalPathState.lastScreen;
    }
    bidirectionalPathState.lastScreen = nullptr;
    if ( lightList != nullptr ) {
        delete lightList;
        lightList = nullptr;
    }
}

bool
BidirectionalPathRaytracer::spikeCheck(const ColorRgb &color) {
    double colAvg = (color.getR() + color.getG() + color.getB()) / 3.0;

    if ( colAvg > 60000 /* Aaaaaaarrrrggggghh */) {
        java::System::out.printf("Spike\n");
        return true;
    }

    if ( colAvg < 0 ) {
        java::System::out.printf("Negative");
        return true;
    }

    return false;
}

void
BidirectionalPathRaytracer::addWithSpikeCheck(
    BidirectionalPathTracingConfiguration *config,
    const BiPath * /*path*/,
    int nx,
    int ny,
    double pix_x,
    double pix_y,
    ColorRgb f,
    double epsilon,
    bool radSample)
{
    if ( config->baseConfig->doDensityEstimation ) {
        const ScreenBuffer *rs;
        ScreenBuffer *ds;
        DensityBuffer *db;
        double baseSize;

        if ( radSample ) {
            rs = config->ref2;
            ds = config->dest2;
            db = config->dBuffer2;
            baseSize = 1.5;
        } else {
            rs = config->ref;
            ds = config->dest;
            db = config->dBuffer;
            baseSize = 5;
        }

        if ( config->deStoreHits && db ) {
            db->add(pix_x, pix_y, f, epsilon);
        } else {
            // Now splat directly into the dest screen
            Vector2Dd center;
            ColorRgb g(0.0, 0.0, 0.0);

            // Get the center:
            center = Vector2Dd(pix_x, pix_y);

            // Convert f into DE quantities
            double factor = rs->getPixXSize() * rs->getPixYSize()
                           * static_cast<double>(config->baseConfig->totalSamples);

            if ( f.average() > epsilon ) {
                g = f.multiply(factor); // Undo part of flux to rad factor

                config->kernel.varCover(center, g, rs, ds,
                                        static_cast<int>(config->baseConfig->totalSamples), config->scaleSamples,
                                        epsilon,
                                        baseSize);
            }
            return;
        }
    }

    if ( config->baseConfig->eliminateSpikes ) {
        if ( !spikeCheck(f) ) {
            config->screen->add(nx, ny, f);
        } else {
            // Wanna see the spikes !
            //  config->screen->Add(config->pixelX, config->pixelY, f);
        }
    } else {
        config->screen->add(nx, ny, f);
    }
}

void
BidirectionalPathRaytracer::handlePathX0(
    const CameraRaySampler *camera,
    RpkBackground *sceneBackground,
    BidirectionalPathTracingConfiguration *config,
    BiPath *path,
    double epsilon)
{
    // The emitting material where the eye path ends, null without material or emission
    const PhongMaterial *endingMaterial = path->eyeEndNode->hit.getMaterial();
    const PhongMaterial *endingEdf = endingMaterial != nullptr && endingMaterial->hasEmission() ? endingMaterial : nullptr;
    const bool endingInEnvironment = path->eyeEndNode->getRayType() == PathRayType::ENVIRONMENT;
    const bool hasEnvironmentBackground = endingInEnvironment && sceneBackground != nullptr;
    ColorRgb oldBsdfEval(0.0, 0.0, 0.0);
    ColorRgb f(0.0, 0.0, 0.0);
    ColorRgb fRad(0.0, 0.0, 0.0);
    BsdfComp oldBsdfComp;
    double factor;
    double pdfLNE;
    double oldPdfLNE;
    double oldPDFLightEval;
    double oldPDFDirEval;
    double oldRRPDFLightEval;
    double oldRRPDFDirEval;
    double pdf = 1.0;
    double weight = 1.0;
    SimpleRaytracingPathNode *eyePrevNode;
    SimpleRaytracingPathNode*eyeEndNode;

    if ( path->eyeSize > config->baseConfig->maximumPathDepth ) {
        return;
    }

    if ( endingEdf != nullptr || hasEnvironmentBackground || config->baseConfig->useSpars ) {
        eyeEndNode = path->eyeEndNode;

        // Store the Bsdf and PDF evaluations that will be overwritten
        // by other values needed to compute the contribution

        eyePrevNode = eyeEndNode->previous(); // Always != nullptr

        oldBsdfEval = eyeEndNode->getBsdfEval();
        oldBsdfComp = eyeEndNode->bsdfComp;
        oldPDFLightEval = eyeEndNode->getPdfFromNext();

        oldPDFDirEval = eyePrevNode->getPdfFromNext();

        oldRRPDFLightEval = eyeEndNode->getRrPdfFromNext();
        oldRRPDFDirEval = eyePrevNode->getRrPdfFromNext();

        oldPdfLNE = path->pdfLNE;

        // Fill in new values
        eyeEndNode->bsdfComp.Clear();

        if ( endingEdf != nullptr ) {
            // Landed on a light : fill in values for BPT
            if ( endingEdf == nullptr ) {
                eyeEndNode->setBsdfEval(ColorRgb(0.0, 0.0, 0.0));
            } else {
                bool shadingPointOk = false;
                SurfaceShadingPoint endShadingPoint = eyeEndNode->hit.shadingPoint(&shadingPointOk, epsilon);
                if ( !shadingPointOk ) {
                    eyeEndNode->setBsdfEval(ColorRgb(0.0, 0.0, 0.0));
                } else {
                eyeEndNode->setBsdfEval(endingEdf->emissionEvaluate(&endShadingPoint, eyeEndNode->getInDirF(), ScatteringComponent::ALL, nullptr));
                }
            }
            eyeEndNode->bsdfComp.Fill(eyeEndNode->getBsdfEval(),
                                        ScatteringComponent::REFLECTION_DIFFUSE);

            if ( config->lightConfig.maxDepth > 0 ) {
                eyeEndNode->setPdfFromNext(config->lightConfig.pointSampler->evalPDF(camera, nullptr, eyeEndNode, epsilon));
                eyeEndNode->setRrPdfFromNext(1.0); // Light point: no Russian R.
            } else {
                // Impossible to generate light point with a light sub path
                eyeEndNode->setPdfFromNext(0.0);
                eyeEndNode->setRrPdfFromNext(0.0);
            }

            if ( config->lightConfig.maxDepth > 1 ) {
                eyePrevNode->setPdfFromNext(config->lightConfig.dirSampler->evalPDF(camera, eyeEndNode, eyePrevNode, epsilon));
                eyePrevNode->setRrPdfFromNext(1.0);
            } else {
                eyePrevNode->setPdfFromNext(0.0);
                eyePrevNode->setRrPdfFromNext(0.0);
            }

            // Compute
            if ( (config->baseConfig->sampleImportantLights) && (config->lightConfig.maxDepth > 0)
                && (path->eyeSize > 2) ) {
                pdfLNE = config->eyeConfig.neSampler->evalPDF(camera, eyePrevNode, eyeEndNode, epsilon);
            } else {
                pdfLNE = eyeEndNode->getPdfFromNext(); // same sampling as light path
            }

            path->pdfLNE = pdfLNE;
        } else if ( hasEnvironmentBackground ) {
            Vector3Dd inDirF = eyeEndNode->getInDirF();
            eyeEndNode->setBsdfEval(RpkBackground::backgroundRadiance(
                sceneBackground,
                nullptr,
                &inDirF,
                nullptr));
            eyeEndNode->bsdfComp.Fill(
                eyeEndNode->getBsdfEval(),
                ScatteringComponent::REFLECTION_DIFFUSE);

            eyeEndNode->setPdfFromNext(0.0);
            eyeEndNode->setRrPdfFromNext(0.0);

            eyePrevNode->setPdfFromNext(0.0);
            eyePrevNode->setRrPdfFromNext(0.0);

            path->pdfLNE = 0.0;
        }

        // Path radiance evaluation
        path->geomConnect = 1.0; // Fake connection for X_0 paths

        if ( config->baseConfig->useSpars ) {
            const SparContribution contribution = config->sparList->handlePath(&config->sparConfig, path);
            fRad = contribution.radiance;
            f = contribution.bptRadiance;
            factor = 1.0; // pdf and weight already taken into account
        } else {
            f = path->evalRadiance();
            factor = path->evalPdfAndWeight(config->baseConfig, &pdf, &weight);
        }

        factor *= static_cast<double>(config->fluxToRadFactor) / static_cast<double>(config->baseConfig->samplesPerPixel);

        if ( config->baseConfig->useSpars ) {
            fRad = fRad.multiply(factor);
            addWithSpikeCheck(config, path, config->pixelX, config->pixelY,
                              config->xSample, config->ySample, fRad, epsilon, true);
            f = f.multiply(factor);
            addWithSpikeCheck(config, path, config->pixelX, config->pixelY,
                              config->xSample, config->ySample, f, epsilon, false);
        } else {
            f = f.multiply(factor);
            addWithSpikeCheck(config, path, config->pixelX, config->pixelY,
                              config->xSample, config->ySample, f, epsilon);
        }

        // Restore the Brdf and PDF evaluations
        path->pdfLNE = oldPdfLNE;
        eyeEndNode->setBsdfEval(oldBsdfEval);
        eyeEndNode->bsdfComp = oldBsdfComp;
        eyeEndNode->setPdfFromNext(oldPDFLightEval);
        eyePrevNode->setPdfFromNext(oldPDFDirEval);
        eyeEndNode->setRrPdfFromNext(oldRRPDFLightEval);
        eyePrevNode->setRrPdfFromNext(oldRRPDFDirEval);
    }
}

ColorRgb
BidirectionalPathRaytracer::computeNeFluxEstimate(
    const CameraRaySampler *camera,
    BidirectionalPathTracingConfiguration *config,
    BiPath *path,
    double epsilon,
    double *pPdf,
    double *pWeight,
    ColorRgb *fRad)
{
    SimpleRaytracingPathNode *eyePrevNode;
    SimpleRaytracingPathNode *lightPrevNode;
    ColorRgb oldBsdfL(0.0, 0.0, 0.0);
    ColorRgb oldBsdfE(0.0, 0.0, 0.0);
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
    ColorRgb f(0.0, 0.0, 0.0);
    SimpleRaytracingPathNode *eyeEndNode;
    SimpleRaytracingPathNode *lightEndNode;

    // Store PDF and BSDF evaluations that will be overwritten
    eyeEndNode = path->eyeEndNode;
    lightEndNode = path->lightEndNode;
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
    path->geomConnect =
            SamplerConfig::pathNodeConnect(camera, eyeEndNode, lightEndNode,
                            &config->eyeConfig, &config->lightConfig,
                            CONNECT_EL | CONNECT_LE | FILL_OTHER_PDF,
                            epsilon,
                            ScatteringComponent::SCATTERING_ALL, ScatteringComponent::SCATTERING_ALL, &path->dirEL);

    path->dirLE = path->dirEL.multiply(-1);

    // Evaluate radiance and pdf and weight
    if ( config->baseConfig->useSpars ) {
        const SparContribution contribution = config->sparList->handlePath(&config->sparConfig, path);
        *fRad = contribution.radiance;
        f = contribution.bptRadiance;
    } else {
        f = path->evalRadiance();

        double factor = path->evalPdfAndWeight(config->baseConfig, pPdf, pWeight);
        f = f.multiply(factor); // Flux estimate
    }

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
handlePathXx : handle a path with eyeSize >= 2 and
light size >= 1
*/
void
BidirectionalPathRaytracer::handlePathXx(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    BidirectionalPathTracingConfiguration *config,
    BiPath *path,
    double epsilon)
{
    ColorRgb f(0.0, 0.0, 0.0);
    ColorRgb fRad(0.0, 0.0, 0.0);
    double oldPdfLNE = 0.0;
    double pdf;
    double weight;
    bool doLNE;
    SimpleRaytracingPathNode newLightNode;
    SimpleRaytracingPathNode *oldLightPath = nullptr;
    SimpleRaytracingPathNode *oldLightEndNode = nullptr;
    int oldLightSize = 0;

    if ( (path->eyeSize + path->lightSize) > config->baseConfig->maximumPathDepth ) {
        return;
    }

    // Check if we need to sample another light point with
    // importance sampling.

    doLNE = (path->lightSize == 1) && config->baseConfig->sampleImportantLights;

    if ( doLNE ) {
        // Replace the current light path with new importance sampled path
        oldLightPath = path->lightPath;
        oldLightSize = path->lightSize;
        oldLightEndNode = path->lightEndNode;

        path->lightPath = &newLightNode;

        newLightNode.setPdfFromPrev(0.0);
        newLightNode.setPdfFromNext(0.0);

        if ( !config->eyeConfig.neSampler->sample(
            camera,
            sceneQuery,
            sceneWorldSceneQueryWorkspace,
            sceneBackground,
            nullptr,
            path->eyeEndNode,
            &newLightNode,
            Rand48::drand48(),
            Rand48::drand48(),
            epsilon) ) {
            // No light point sampled, no contribution possible

            path->lightPath = oldLightPath;
            return;
        }

        // Compute the normal sampling pdf for the new path/point
        oldPdfLNE = path->pdfLNE;
        path->pdfLNE = newLightNode.getPdfFromPrev();
        newLightNode.setPdfFromPrev(config->lightConfig.pointSampler->evalPDF(camera, nullptr, &newLightNode, epsilon));

        path->lightEndNode = &newLightNode;
    }

    if ( RayTools::pathNodesVisible(sceneQuery, sceneWorldSceneQueryWorkspace, path->eyeEndNode, path->lightEndNode, epsilon) ) {
        f = computeNeFluxEstimate(camera, config, path, epsilon, &pdf, &weight, &fRad);

        double factor = static_cast<double>(config->fluxToRadFactor) / static_cast<double>(config->baseConfig->samplesPerPixel);
        f = f.multiply(factor);
        addWithSpikeCheck(config, path, config->pixelX, config->pixelY,
                          config->xSample, config->ySample, f, epsilon);

        if ( config->baseConfig->useSpars ) {
            fRad = fRad.multiply(factor);
            addWithSpikeCheck(config, path, config->pixelX, config->pixelY,
                              config->xSample, config->ySample, fRad, epsilon, true);
        }
    }

    if ( doLNE ) {
        // Restore the current light path
        path->lightPath = oldLightPath;
        path->lightSize = oldLightSize;
        path->lightEndNode = oldLightEndNode;
        path->pdfLNE = oldPdfLNE;
    }
}

void
BidirectionalPathRaytracer::handlePath1X(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    BidirectionalPathTracingConfiguration *config,
    BiPath *path,
    double epsilon)
{
    double oldPdfLNE;

    if ( (path->eyeSize + path->lightSize) > config->baseConfig->maximumPathDepth ) {
        return;
    }

    // We don't do light importance sampling for particle tracing paths
    oldPdfLNE = path->pdfLNE;
    path->pdfLNE = config->lightPath->getPdfFromPrev();

    // First we need to determine if the lightEndNode can be seen from
    // the camera. At the same time the pixel hit is computed
    double pixX;
    double pixY;
    if ( RayTools::eyeNodeVisible(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            path->eyeEndNode,
            path->lightEndNode,
            &pixX,
            &pixY,
            epsilon) ) {
        int nx;
        int ny;
        ColorRgb f(0.0, 0.0, 0.0);
        ColorRgb fRad(0.0, 0.0, 0.0);
        double pdf;
        double weight;

        // Visible !
        f = computeNeFluxEstimate(camera, config, path, epsilon, &pdf, &weight, &fRad);

        config->screen->getPixel(pixX, pixY, &nx, &ny);

        double factor = (ScreenBuffer::computeFluxToRadFactor(camera, nx, ny, epsilon) / static_cast<double>(config->baseConfig->totalSamples));
        f = f.multiply(factor);

        addWithSpikeCheck(config, path, nx, ny, pixX, pixY, f, epsilon);

        if ( config->baseConfig->useSpars ) {
            fRad = fRad.multiply(factor);
            addWithSpikeCheck(config, path, nx, ny, pixX, pixY, fRad, epsilon, true);
        }
    }

    // Restore
    path->pdfLNE = oldPdfLNE;
}

void
BidirectionalPathRaytracer::bpCombinePaths(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    BidirectionalPathTracingConfiguration *config,
    double epsilon)
{
    int eyeSize;
    int lightSize;
    bool eyeSubPathDone;
    bool lightSubPathDone;
    SimpleRaytracingPathNode *eyeEndNode;
    SimpleRaytracingPathNode *lightEndNode;
    SimpleRaytracingPathNode *eyePath;
    SimpleRaytracingPathNode *lightPath;
    BiPath path;

    eyePath = config->eyePath;
    lightPath = config->lightPath;

    // Compute pdfLNE for the second point in the light path
    if ( config->lightPath ) {
        // Single light point get importance sampled, so compute
        // the pdf for it, in order to get correct weights.
        if ( config->baseConfig->sampleImportantLights && config->lightPath->next() ) {
            config->pdfLNE =
                    config->eyeConfig.neSampler->evalPDF(camera, lightPath->next(), lightPath, epsilon);
        } else {
            config->pdfLNE = lightPath->getPdfFromPrev();
        }
    } else {
        config->pdfLNE = 0.0;
    }

    path.eyePath = eyePath;
    path.lightPath = lightPath;
    path.pdfLNE = config->pdfLNE;

    // Loop over all possible paths that can be constructed from
    // the eye and light path
    eyeSubPathDone = false;
    eyeSize = 1;  // Always include the eye point!
    eyeEndNode = eyePath;

    while ( !eyeSubPathDone ) {
        // Handle direct hit on light (lightSize = 0)

        if ( eyeSize > 1 ) {
            path.eyeSize = eyeSize;
            path.eyeEndNode = eyeEndNode;
            path.lightSize = 0;
            path.lightEndNode = nullptr;

            handlePathX0(camera, sceneBackground, config, &path, epsilon);
        }

        // Handle lightSize > 0 (with N.E.E.)
        lightSubPathDone = lightPath == nullptr;
        lightSize = 1; // lightSize == 0 handled in X_0
        lightEndNode = lightPath;

        while ( !lightSubPathDone ) {
            // Compute N.E.

            if ( eyeSize > 1 ) {
                // printf("Handle : E %i L %i\n", eyeSize, lightSize);

                path.eyeSize = eyeSize;
                path.eyeEndNode = eyeEndNode;
                path.lightSize = lightSize;
                path.lightEndNode = lightEndNode;
                handlePathXx(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, &path, epsilon);
            } else {
                path.eyeSize = eyeSize;
                path.eyeEndNode = eyeEndNode;
                path.lightSize = lightSize;
                path.lightEndNode = lightEndNode;
                handlePath1X(camera, sceneQuery, sceneSceneQueryWorkspace, config, &path, epsilon);
            }

            if ( lightEndNode->ends() ) {
                lightSubPathDone = true;
            } else {
                lightSize++;
                lightEndNode = lightEndNode->next();
            }
        }

        if ( eyeEndNode->ends() ) {
            eyeSubPathDone = true;
        } else {
            eyeSize++;
            eyeEndNode = eyeEndNode->next();
        }
    }
}

ColorRgb
BidirectionalPathRaytracer::bpCalcPixel(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    int nx,
    int ny,
    BidirectionalPathTracingConfiguration *config)
{
    double x1;
    double x2;
    ColorRgb result(0.0, 0.0, 0.0);
    StratifiedSampling2D stratifiedSampling2D(config->baseConfig->samplesPerPixel);
    SimpleRaytracingPathNode *pixNode;
    SimpleRaytracingPathNode *nextNode;

    result = ColorRgb(0.0, 0.0, 0.0);

    // We sample the eye here since it's always the same point
    if ( config->eyePath == nullptr ) {
        config->eyePath = new SimpleRaytracingPathNode;
    }

    config->eyeConfig.pointSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nullptr, nullptr, config->eyePath, 0, 0, Numeric::EPSILON);
    static_cast<PixelSampler *>(config->eyeConfig.dirSampler)->SetPixel(camera, nx, ny, nullptr);

    // Provide a node for the pixel sampling
    pixNode = config->eyePath->next();

    if ( pixNode == nullptr ) {
        pixNode = new SimpleRaytracingPathNode;
        config->eyePath->attach(pixNode);
    }

    nextNode = pixNode->next();
    if ( nextNode == nullptr ) {
        nextNode = new SimpleRaytracingPathNode;
        pixNode->attach(nextNode);
    }

    config->pixelX = nx;
    config->pixelY = ny;
    config->fluxToRadFactor = ScreenBuffer::computeFluxToRadFactor(camera, nx, ny, Numeric::EPSILON);

    for ( int i = 0; i < config->baseConfig->samplesPerPixel; i++ ) {
        if ( config->eyeConfig.maxDepth > 1 ) {
            // Generate an eye path
            stratifiedSampling2D.sample(&x1, &x2);

            config->eyePath->setRayType(PathRayType::STARTS);

            Vector2Dd tmpVec2D = config->screen->getPixelCenter(static_cast<int>(x1), static_cast<int>(x2));
            config->xSample = tmpVec2D.x(); // pix_x + (camera.getPixelWidth() * x1)
            config->ySample = tmpVec2D.y(); // pix_y + (camera.getPixelHeight() * x2)

            if ( config->eyeConfig.dirSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nullptr, config->eyePath, pixNode, x1, x2, Numeric::EPSILON) ) {
                pixNode->assignBsdfAndNormal();
                config->eyeConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, Numeric::EPSILON);
            }
        } else {
            config->eyePath->setRayType(PathRayType::STOPS);
        }

        // Generate a light path
        if ( config->lightConfig.maxDepth > 0 ) {
            config->lightPath = config->lightConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config->lightPath, Numeric::EPSILON);
        } else {
            // Normally this is already so, so no delete necessary ?!
            config->lightPath = nullptr;
        }

        // Connect all endpoints and compute contribution
        bpCombinePaths(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, Numeric::EPSILON);
    }

    // Radiance contributions are added to the screen buffer directly
    if ( config->baseConfig->doDensityEstimation ) {
        if ( config->dBuffer != nullptr ) {
            result = config->screen->get(nx, ny);
        } else {
            result = config->dest->get(nx, ny);
        }
    } else {
        result = config->screen->get(nx, ny);
    }

    return result;
}

void
BidirectionalPathRaytracer::doBptAndSubsequentImages(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    BidirectionalPathTracingConfiguration *config) const
{
    int maxSamples;
    int nrIterations;
    char *format1 = new char[STRINGS_SIZE];
    char *format2 = new char[STRINGS_SIZE];
    char *filename = new char[STRINGS_SIZE];

    // Do some trick to render several images, with different
    // number of samples per pixel.

    // Get the highest power of two < number of samples
    nrIterations = static_cast<int>(java::Math::log(static_cast<double>(bidirectionalPathState.baseConfig.samplesPerPixel)) /
                                    java::Math::log(2.0));
    maxSamples = static_cast<int>(java::Math::pow(2.0, nrIterations));

    nrIterations += 1; // First two are 1 and 1

    java::System::out.printf("nrIter %i, maxSamples %i, origSamples %i\n", nrIterations,
           maxSamples, bidirectionalPathState.baseConfig.samplesPerPixel);

    java::System::out.printf("Base name '%s'\n", bidirectionalPathState.baseFilename);

    // Numbers are placed after the last point. If
    // no point is given, both ppm.gz and tif images
    // are saved.
    const char *lastOcc = strrchr(bidirectionalPathState.baseFilename, '.');

    if ( lastOcc == nullptr ) {
        std::snprintf(
            format1,
            STRINGS_SIZE,
            "%s%%i.tif",
            bidirectionalPathState.baseFilename);
        std::snprintf(
            format2,
            STRINGS_SIZE,
            "%s%%i.ppm.gz",
            bidirectionalPathState.baseFilename);
    } else {
        strncpy(format1, bidirectionalPathState.baseFilename, lastOcc - bidirectionalPathState.baseFilename);
        strcat(format1, "%i");
        strcat(format1, lastOcc);
        format2[0] = '\0';
    }

    java::System::out.printf("Format 1 '%s'\n", format1);
    java::System::out.printf("Format 2 '%s'\n", format2);

    // Now trace the screen several times, each time
    // with twice the number of samples as the previous
    // time. The screen buffer is scaled by 0.5 each iteration

    int currentSamples = 1;
    int totalSamples = 1;

    for ( int i = 0; i < nrIterations; i++ ) {
        // Halve the screen contributions
        if ( i > 0 ) {
            config->screen->scaleRadiance(0.5);
            config->screen->setAddScaleFactor(0.5);
        }

        config->baseConfig->samplesPerPixel = currentSamples;
        config->baseConfig->totalSamples = currentSamples * static_cast<int>(camera->getViewportXSize()) * static_cast<int>(camera->getViewportYSize());

        ScreenIterate::sequential(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            BidirectionalPathRaytracer::bpCalcPixel,
            config,
            *config->toneMapOptions);

        config->screen->render();

        // Save images
        if ( format1[0] != '\0' ) {
            std::snprintf(filename, STRINGS_SIZE, format1, totalSamples);
            config->screen->writeFile(filename);
        }
        if ( format2[0] != '\0' ) {
            std::snprintf(filename, STRINGS_SIZE, format2, totalSamples);
            config->screen->writeFile(filename);
        }

        if ( i > 0 ) {
            currentSamples *= 2;
        }

        totalSamples += currentSamples;
    }

    delete[] format1;
    delete[] format2;
    delete[] filename;
}

void
BidirectionalPathRaytracer::doBptDensityEstimation(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    BidirectionalPathTracingConfiguration *config,
    double epsilon) const
{
    char *fileName = new char[STRINGS_SIZE];

    // mainInitApplication the screens, one reference one destination
    config->ref = new ScreenBuffer(nullptr, camera, config->toneMapOptions);
    config->dest = new ScreenBuffer(nullptr, camera, config->toneMapOptions);

    config->ref->setFactor(1.0);
    config->dest->setFactor(1.0);

    config->dBuffer = new DensityBuffer(config->ref, config->baseConfig);

    if ( config->baseConfig->useSpars ) {
        config->ref2 = new ScreenBuffer(nullptr, camera, config->toneMapOptions);
        config->dest2 = new ScreenBuffer(nullptr, camera, config->toneMapOptions);

        config->ref2->setFactor(1.0);
        config->dest2->setFactor(1.0);

        config->dBuffer2 = new DensityBuffer(config->ref2, config->baseConfig);
    } else {
        config->ref2 = nullptr;
        config->dest2 = nullptr;
        config->dBuffer2 = nullptr;
    }

    // First make a run with D.E. to build ref
    config->baseConfig->samplesPerPixel = 1;
    config->baseConfig->totalSamples = (config->baseConfig->samplesPerPixel *
                                        config->ref->getHRes() * config->ref->getVRes());

    config->deStoreHits = true;

    // Do the run
    ScreenIterate::sequential(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        BidirectionalPathRaytracer::bpCalcPixel,
        config,
        *config->toneMapOptions);

    // Now we have a noisy screen in dest and hits in double buffer

    // Density estimation
    config->dBuffer->reconstruct(); // Estimates ref with fixed kernel width
    config->ref->render();

    if ( config->dBuffer2 ) {
        config->dBuffer2->reconstruct(); // Estimates ref with fixed kernel width
        config->ref2->render();
    }

    // Now reconstruct the hits using variable kernels
    config->dBuffer->reconstructVariable(config->dest, epsilon, 5.0);
    config->dest->render();

    if ( config->dBuffer2 ) {
        config->dBuffer2->reconstructVariable(config->dest2, epsilon, 1.5);
        config->dest2->render();
    }

    delete config->dBuffer; // Not needed anymore
    config->dBuffer = nullptr;


    if ( config->dBuffer2 ) {
        delete config->dBuffer2; // Not needed anymore
        config->dBuffer2 = nullptr;
    }

    // We have a better approximation in dest based on some samples per pixel BPT
    // We will now do subsequent BPT passes, adding the hits directly to dest
    config->deStoreHits = false;

    int numberOfIterations =
        static_cast<int>(java::Math::floor(
            java::Math::log(static_cast<double>(bidirectionalPathState.baseConfig.samplesPerPixel)) /
            java::Math::log(2.0)));
    int maxSamples = static_cast<int>(java::Math::pow(2.0, numberOfIterations));

    java::System::out.printf("Doing %i iterations, thus %i samples per pixel\n", numberOfIterations, maxSamples);

    int oldSPP = config->baseConfig->samplesPerPixel; // These were stored
    int newSPP = oldSPP;
    int oldTotalSPP = oldSPP;
    int newTotalSPP = oldTotalSPP + newSPP;

    for ( int i = 1; i <= numberOfIterations; i++ ) {
        java::System::out.printf("Doing run with %i samples, %i samples already done\n", newSPP, oldTotalSPP);

        // copy dest to ref

        config->ref->copy(config->dest, camera);

        if ( config->ref2 ) {
            config->ref2->copy(config->dest2, camera);
        }

        // Rescale dest: nOld / nNew
        config->dest->scaleRadiance(static_cast<double>(oldTotalSPP) / static_cast<double>(newTotalSPP));

        // Set scale factor for added radiance in this run
        config->dest->setAddScaleFactor(static_cast<double>(newSPP) / static_cast<double>(newTotalSPP));

        if ( config->dest2 ) {
            // Rescale dest: nOld / nNew
            config->dest2->scaleRadiance(static_cast<double>(oldTotalSPP) / static_cast<double>(newTotalSPP));

            // Set scale factor for added radiance in this run
            config->dest2->setAddScaleFactor(static_cast<double>(newSPP) / static_cast<double>(newTotalSPP));
        }

        // Set current vars
        config->baseConfig->samplesPerPixel = newSPP;
        config->baseConfig->totalSamples = (config->baseConfig->samplesPerPixel *
                                            config->ref->getHRes() * config->ref->getVRes());

        config->scaleSamples = newTotalSPP; // Base kernel size on total #s/pix

        // Iterate screen : nNew - nOld, using an appropriate scale factor

        ScreenIterate::sequential(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            BidirectionalPathRaytracer::bpCalcPixel,
            config,
            *config->toneMapOptions);

        // Render screen & write

        config->dest->render();
        std::snprintf(fileName, STRINGS_SIZE, "deScreen%i.ppm.gz", newTotalSPP);

        if ( config->dest2 ) {
            config->dest2->render();
            std::snprintf(fileName, STRINGS_SIZE, "de2Screen%i.ppm.gz", newTotalSPP);

            // Merge two images (just add!) into screen
            config->screen->merge(config->dest, config->dest2, camera);
            config->screen->render();
            std::snprintf(fileName, STRINGS_SIZE, "deMRGScreen%i.ppm.gz", newTotalSPP);
        } else {
            config->screen->copy(config->dest, camera);
        }

        // Update vars
        newSPP = newSPP * 2;
        oldTotalSPP = newTotalSPP;
        newTotalSPP = oldTotalSPP + newSPP;
    }

    delete config->dest;
    delete config->ref;
    if ( config->ref2 ) {
        delete config->ref2;
    }
    if ( config->dest2 ) {
        delete config->dest2;
    }
    delete[] fileName;
}

#endif
