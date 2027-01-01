package vsdk.toolkit.raycasting.stochasticRaytracing;

import vsdk.toolkit.environment.geometry.elements.Numeric;
import java.util.ArrayList;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;

import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.mathCore.numericalAnalysis.monteCarlo.StratifiedSampling2D;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.ImageOutputTarget;
import vsdk.toolkit.raycasting.bidirectionalRaytracing.LightList;
import vsdk.toolkit.render.sampling.MultipleImportanceSampling;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.RayTools;
import vsdk.toolkit.raycasting.common.RayTracer;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.photonMap.PhotonMapRadianceMethod;
import vsdk.toolkit.raycasting.raytracing.NextEventSampler;
import vsdk.toolkit.raycasting.raytracing.PixelSampler;
import vsdk.toolkit.raycasting.raytracing.SampleConnectionFlags;
import vsdk.toolkit.raycasting.raytracing.SamplerConfig;
import vsdk.toolkit.raycasting.raytracing.ScreenIterate;
import vsdk.toolkit.scene.builder.ScreenBuffer;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.RadianceMethodAlgorithm;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public final class StochasticRaytracer extends RayTracer {
    private static final double PHOTON_MAP_MIN_DIST = 0.02;
    private static final double PHOTON_MAP_MIN_DIST2 = PHOTON_MAP_MIN_DIST * PHOTON_MAP_MIN_DIST;
    private static String name = "Stochastic Raytracing & Final Gathers";
    private LightList lightList;
    private StochasticRayTracingState rayTracingState;

    public StochasticRaytracer(
        LightList inLightList,
        StochasticRayTracingState inRayTracingState)
    {
        lightList = inLightList;
        rayTracingState = inRayTracingState;
    }

    @Override
    public void defaults() {
        // Defaults are owned by the caller-provided StochasticRayTracingState instance.
    }

    @Override
    public String getName() {
        return name;
    }

    @Override
    public void initialize(ArrayList<Patch> lightPatches) {
    }

    // Workers own their samplers, lights and traversal scratch and write disjoint rows.
    private static final class FinalTraceWorker implements Callable<RenderRayStatistics> {
        private final Scene scene;
        private final CameraRaySampler raySampler;
        private final ColorRgb[] pixels;
        private final int firstRow;
        private final int rowStride;
        private final StochasticRaytracerCallbackData callback;

        FinalTraceWorker(Scene scene, RadianceMethod radianceMethod, ToneMappingContext toneMapOptions,
                         boolean smoothShading, StochasticRayTracingState state,
                         ColorRgb[] pixels, int firstRow, int rowStride) {
            this.scene = scene;
            this.raySampler = new CameraRaySampler(scene.camera);
            this.pixels = pixels;
            this.firstRow = firstRow;
            this.rowStride = rowStride;
            callback = new StochasticRaytracerCallbackData(
                new StochasticRaytracingConfiguration(raySampler, state, scene.lightSourcePatchList,
                    radianceMethod, toneMapOptions, null, false), radianceMethod, smoothShading);
        }

        @Override
        public RenderRayStatistics call() throws InterruptedException {
            SceneQuery query = scene.getSceneQuery();
            SceneQueryWorkspace workspace = new SceneQueryWorkspace(query);
            RenderRayStatistics rayStatistics = new RenderRayStatistics();
            workspace.setRayStatistics(rayStatistics);
            StochasticRaytracingConfiguration config = callback.config;
            int width = (int)scene.camera.getViewportXSize();
            try {
                for ( int y = firstRow; y < (int)scene.camera.getViewportYSize(); y += rowStride ) {
                    if ( Thread.currentThread().isInterrupted() ) {
                        throw new InterruptedException();
                    }
                    for ( int x = 0; x < width; x++ ) {
                        int pixel = y * width + x;
                        config.getSampleSequence().startSequence(pixel ^ (int)config.baseSeed);
                        pixels[pixel] = calcPixel(raySampler, query, workspace, scene.background, x, y, callback);
                    }
                }
                return rayStatistics;
            } finally {
                config.release();
            }
        }
    }

    private void traceRandomWalkInParallel(Scene scene, RadianceMethod radianceMethod,
                                           boolean smoothShading, StochasticRaytracingConfiguration config) {
        int width = (int)scene.camera.getViewportXSize();
        int height = (int)scene.camera.getViewportYSize();
        int workers = Math.min(rayTracingState.getRandomWalkFinalThreads(), height);
        RenderRayStatistics stats = rayTracingState.rayStatistics;
        stats.clear();
        System.err.printf("Tracing Random Walk final image with %d workers%n", workers);

        ColorRgb[] pixels = new ColorRgb[Math.multiplyExact(width, height)];
        ArrayList<FinalTraceWorker> tasks = new ArrayList<>(workers);
        for ( int i = 0; i < workers; i++ ) {
            tasks.add(new FinalTraceWorker(scene, radianceMethod, config.toneMapOptions,
                smoothShading, rayTracingState, pixels, i, workers));
        }
        ExecutorService executor = Executors.newFixedThreadPool(workers);
        try {
            for ( Future<RenderRayStatistics> task : executor.invokeAll(tasks) ) {
                stats.add(task.get());
            }
        } catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
            throw new IllegalStateException("Interrupted while tracing the Random Walk image", e);
        } catch ( ExecutionException e ) {
            throw new IllegalStateException("Random Walk final tracing failed", e.getCause());
        } finally {
            executor.shutdownNow();
        }

        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                config.screen.add(x, y, pixels[y * width + x]);
            }
        }
    }

    /**
Raytrace the current scene as seen with the current camera. If fp
is not a nullptr pointer, write the ray-traced image to the file
pointed to by 'fp'
*/
    @Override
    public void execute(
        ImageOutputTarget ip,
        Scene scene,
        RadianceMethod radianceMethod,
        ToneMappingContext toneMapOptions,
        boolean smoothShading,
        boolean backfaceCulling,
        double epsilon)
    {
        if ( toneMapOptions == null ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "StochasticRaytracer::execute", "Tone mapping context not provided");
        }

        final CameraRaySampler raySampler = new CameraRaySampler(scene.camera);
        StochasticRaytracingConfiguration config = new StochasticRaytracingConfiguration(
            raySampler,
            rayTracingState,
            scene.lightSourcePatchList,
            radianceMethod,
            toneMapOptions,
            lightList); // config filled in by constructor
        StochasticRaytracerCallbackData callbackData =
            new StochasticRaytracerCallbackData(config, radianceMethod, smoothShading);

        // Frame Coherent sampling : init fixed seed
        if ( rayTracingState.doFrameCoherent != 0 ) {
            Rand48.srand48(rayTracingState.baseSeed);
        }

        boolean parallelRequested = radianceMethod != null && radianceMethod.className == RadianceMethodAlgorithm.RANDOM_WALK
            && rayTracingState.getRandomWalkFinalThreads() > 1;
        boolean parallelSupported = rayTracingState.radMode == RayTracingRadMode.STORED_NONE
            && rayTracingState.reflectionSampling == RayTracingSamplingMode.BRDF_SAMPLING
            && rayTracingState.doFrameCoherent == 0 && rayTracingState.doCorrelatedSampling == 0;
        if ( parallelRequested && !parallelSupported ) {
            Logger.reportMessage(this, Logger.WARNING, "execute",
                "Random Walk parallel final tracing requires BRDF sampling without stored radiance, "
                + "or coherent or correlated sampling; tracing serially");
        }

        if ( parallelRequested && parallelSupported ) {
            traceRandomWalkInParallel(scene, radianceMethod, smoothShading, config);
        } else if ( rayTracingState.progressiveTracing == 0 ) {
            ScreenIterate.sequential(
                raySampler,
                scene.getSceneQuery(),
                scene.getSceneQueryWorkspace(),
                scene.background,
                StochasticRaytracer::calcPixel,
                callbackData,
                toneMapOptions);
        } else {
            ScreenIterate.progressive(
                raySampler,
                scene.getSceneQuery(),
                scene.getSceneQueryWorkspace(),
                scene.background,
                StochasticRaytracer::calcPixel,
                callbackData,
                toneMapOptions);
        }

        config.screen.render();

        if ( ip != null ) {
            config.screen.writeFile(ip);
        }

        rayTracingState.lastScreen = config.screen;
        config.screen = null;
        lightList = config.rayTracingLightList;
        config.release();
    }

    @Override
    public boolean saveImage(ImageOutputTarget imageOutputTarget) {
        if ( imageOutputTarget != null && rayTracingState.lastScreen != null ) {
            rayTracingState.lastScreen.sync();
            rayTracingState.lastScreen.writeFile(imageOutputTarget);
            return true;
        } else {
            return false;
        }
    }

    @Override
    public void terminate() {
        rayTracingState.lastScreen = null;
        lightList = null;
    }

    private static ColorRgb stochasticRaytracerGetScatteredRadiance(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode thisNode,
        StochasticRaytracingConfiguration config,
        StorageReadout readout,
        RadianceMethod radianceMethod,
        boolean smoothShading,
        double epsilon)
    {
        int siCurrent; // What scatter block are we handling
        ScatterInfo si;

        SimpleRaytracingPathNode newNode = new SimpleRaytracingPathNode();
        thisNode.attach(newNode);

        ColorRgb result = new ColorRgb();
        result = new ColorRgb(0.0, 0.0, 0.0);

        if ( (config.samplerConfig.surfaceSampler == null) ||
            (thisNode.getDepth() >= config.samplerConfig.maxDepth) ) {
            // No scattering
            return result;
        }

        if ( (config.siStorage.flags != 0) &&
            (readout == StorageReadout.SCATTER) ) {
            // Do storage components
            si = config.siStorage;
            siCurrent = -1;
        } else {
            // No direct light using storage components
            si = config.siOthers[0];
            siCurrent = 0;
        }

        while ( siCurrent < config.siOthersCount ) {
            int numberOfSamples;

            if ( si.DoneSomePreviousBounce(thisNode) ) {
                numberOfSamples = si.nrSamplesAfter;
            } else {
                numberOfSamples = si.nrSamplesBefore;
            } // First bounce of this kind

            // A small optimisation to prevent sampling surface that
            // don't have this scattering component.

            if ( numberOfSamples > 2 ) {
                // Some bigger value may be more efficient
                ColorRgb albedo = new ColorRgb();
                albedo = new ColorRgb(0.0, 0.0, 0.0);
                if ( thisNode.useBsdf != null ) {
                    boolean[] shadingPointOk = {false};
                    thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
                    if ( shadingPointOk[0] ) {
                        albedo = new ColorRgb(thisNode.useBsdf.scatteredPower(si.flags, null));
                    } else {
                        albedo = new ColorRgb(0.0, 0.0, 0.0);
                    }
                }
                if ( albedo.average() < epsilon ) {
                    // Skip, no contribution anyway
                    numberOfSamples = 0;
                }
            }

            // Do we need to compute scattered radiance at all...
            if ((numberOfSamples > 0) && (thisNode.getDepth() + 1 < config.samplerConfig.maxDepth) ) {
                double[] x1 = new double[1];
                double[] x2 = new double[1];
                double factor;
                StratifiedSampling2D stratified = new StratifiedSampling2D(numberOfSamples);
                ColorRgb radiance;
                boolean doRR = thisNode.getDepth() >= config.samplerConfig.minDepth;

                for ( int i = 0; i < numberOfSamples; i++ ) {
                    stratified.sample(x1, x2, config.getSampleSequence());

                    // Surface sampling
                    if ( config.samplerConfig.surfaceSampler.sample(
                            camera,
                            sceneQuery,
                            sceneSceneQueryWorkspace,
                            sceneBackground,
                            thisNode.previous(),
                            thisNode,
                            newNode, x1[0], x2[0],
                            epsilon,
                            doRR,
                            si.flags)
                         && ((newNode.getRayType() != PathRayType.ENVIRONMENT) || (config.backgroundIndirect)) ) {
                        if ( newNode.getRayType() != PathRayType.ENVIRONMENT ) {
                            newNode.assignBsdfAndNormal();
                        }

                        // Frame coherent & correlated sampling
                        if ( config.doFrameCoherent != 0 || config.doCorrelatedSampling != 0 ) {
                            config.seedConfig.save(newNode.getDepth());
                        }

                        // Get the incoming radiance
                        if ( siCurrent == -1 ) {
                            // Storage bounce
                            radiance = stochasticRaytracerGetRadiance(
                                camera,
                                sceneQuery,
                                sceneSceneQueryWorkspace,
                                sceneBackground,
                                newNode,
                                config,
                                StorageReadout.READ_NOW,
                                numberOfSamples,
                                radianceMethod,
                                smoothShading, epsilon);
                        } else {
                            radiance = stochasticRaytracerGetRadiance(
                                camera,
                                sceneQuery,
                                sceneSceneQueryWorkspace,
                                sceneBackground,
                                newNode,
                                config,
                                readout,
                                numberOfSamples,
                                radianceMethod,
                                smoothShading, epsilon);
                        }

                        // Frame coherent & correlated sampling
                        if ( config.doFrameCoherent != 0 || config.doCorrelatedSampling != 0 ) {
                            config.seedConfig.Restore(newNode.getDepth());
                        }

                        // Collect outgoing radiance
                        factor = newNode.getGeometricFactor() / (newNode.getPdfFromPrev() * numberOfSamples);

                        radiance = radiance.multiply((double)factor).multiply(thisNode.getBsdfEval());
                        result = radiance.add(result);
                    }
                }
            }

            // Next scatter info block
            siCurrent++;
            if ( siCurrent < config.siOthersCount ) {
                si = config.siOthers[siCurrent];
            }
        }

        thisNode.setNext(null);
        return result;
    }

    private static ColorRgb srGetDirectRadiance(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode prevNode,
        StochasticRaytracingConfiguration config,
        StorageReadout readout,
        double epsilon)
    {
        ColorRgb result = new ColorRgb();
        ColorRgb radiance = new ColorRgb();
        result = new ColorRgb(0.0, 0.0, 0.0);
        Vector3Dd[] dirEL = {new Vector3Dd()};

        if ( readout == StorageReadout.READ_NOW && config.radMode == RayTracingRadMode.STORED_PHOTON_MAP ) {
            // We're reading out D|G, specular not with direct light
            return result;
        }

        NextEventSampler nes = config.samplerConfig.neSampler;
        int bsdfAll = ScatteringComponent.REFLECTION_DIFFUSE
            | ScatteringComponent.REFLECTION_GLOSSY
            | ScatteringComponent.REFLECTION_SPECULAR
            | ScatteringComponent.TRANSMISSION_DIFFUSE
            | ScatteringComponent.TRANSMISSION_GLOSSY
            | ScatteringComponent.TRANSMISSION_SPECULAR;
        int bsdfSpec = ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR;

        // Check if N.E.E. can give a contribution. I.e. not inside
        // a medium or just about to leave to vacuum
        if ( (nes != null) &&
            (config.nextEventSamples > 0) &&
            (prevNode.getDepth() + 1 < config.samplerConfig.maxDepth) ) {
            SimpleRaytracingPathNode lightNode = new SimpleRaytracingPathNode();
            double[] x1 = new double[1];
            double[] x2 = new double[1];
            double geom;
            double weight;
            double cl;
            double cr;
            double factor;
            double nrs;
            boolean lightsToDo = true;

            if ( config.lightMode == RayTracingLightMode.ALL_LIGHTS ) {
                lightsToDo = nes.ActivateFirstUnit();
            }

            while ( lightsToDo ) {
                StratifiedSampling2D stratified = new StratifiedSampling2D(config.nextEventSamples);

                for ( int i = 0; i < config.nextEventSamples; i++ ) {
                    // Light sampling
                    stratified.sample(x1, x2, config.getSampleSequence());

                    if ( config.samplerConfig.neSampler.sample(
                        camera,
                        sceneQuery,
                        sceneSceneQueryWorkspace,
                        sceneBackground,
                        prevNode.previous(),
                        prevNode,
                        lightNode,
                        x1[0],
                        x2[0],
                        epsilon,
                        true,
                        bsdfAll)
                        && ( RayTools.pathNodesVisible(sceneQuery, sceneSceneQueryWorkspace, prevNode, lightNode, epsilon) ) ) {
                        // Now connect for all applicable scatter-info's
                        int siCurrent;
                        ScatterInfo si;

                        if ( (config.siStorage.flags != 0) && (readout == StorageReadout.SCATTER) ) {
                            // Do storage components
                            si = config.siStorage;
                            siCurrent = -1;
                        } else {
                            // No direct light using storage components
                            si = config.siOthers[0];
                            siCurrent = 0;
                        }

                        while ( siCurrent < config.siOthersCount ) {
                            boolean doSi = true;

                            if ( ((config.reflectionSampling == RayTracingSamplingMode.PHOTON_MAP_SAMPLING)
                                || (config.reflectionSampling == RayTracingSamplingMode.CLASSICAL_SAMPLING))
                                && ( (si.flags & bsdfSpec) != 0 ) ) {
                                // Perfect mirror reflection, no n.e.e.
                                doSi = false;
                            }

                            if ( doSi ) {
                                // Connect using correct flags
                                geom = SamplerConfig.pathNodeConnect(
                                    camera,
                                    prevNode,
                                    lightNode,
                                    config.samplerConfig,
                                    null, // No light config
                                    SampleConnectionFlags.CONNECT_EL,
                                    epsilon,
                                    si.flags,
                                    bsdfAll,
                                    dirEL);

                                // Contribution of this sample (with Multiple Imp. S.)

                                if ( config.reflectionSampling == RayTracingSamplingMode.CLASSICAL_SAMPLING ) {
                                    weight = 1.0;
                                } else {
                                    // N direct * pdf  for the n.e.e.
                                    cl = MultipleImportanceSampling.power(config.nextEventSamples * lightNode.getPdfFromPrev());

                                    // N scatter * pdf  for possible scattering
                                    if ( si.DoneSomePreviousBounce(prevNode) ) {
                                        nrs = si.nrSamplesAfter;
                                    } else {
                                        nrs = si.nrSamplesBefore;
                                    }

                                    cr = MultipleImportanceSampling.power(nrs * lightNode.getPdfFromNext());

                                    // Are we deep enough to do russian roulette
                                    if ( lightNode.getDepth() >= config.samplerConfig.minDepth ) {
                                        cr *= MultipleImportanceSampling.power(lightNode.getRrPdfFromNext());
                                    }

                                    weight = MultipleImportanceSampling.weight(cl, cr);
                                }

                                factor = weight * geom / (lightNode.getPdfFromPrev() *
                                                          config.nextEventSamples);
                                radiance = prevNode.getBsdfEval().multiply((double)factor).multiply(lightNode.getBsdfEval());

                                // Collect outgoing radiance
                                result = result.add(radiance);
                            } // if not photon map or no caustic path

                            // Next scatter info block
                            siCurrent++;
                            if ( siCurrent < config.siOthersCount ) {
                                si = config.siOthers[siCurrent];
                            }
                        }
                    }
                }

                if ( config.lightMode == RayTracingLightMode.ALL_LIGHTS ) {
                    lightsToDo = nes.ActivateNextUnit();
                } else {
                    lightsToDo = false;
                }
            }
        }
        return result;
    }

    private static ColorRgb stochasticRaytracerGetRadiance(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode thisNode,
        StochasticRaytracingConfiguration config,
        StorageReadout readout,
        int usedScatterSamples,
        RadianceMethod radianceMethod,
        boolean smoothShading,
        double epsilon)
    {
        ColorRgb result = new ColorRgb();
        ColorRgb radiance = new ColorRgb();
        int edfFlags = 0x01 | 0x02 | 0x04;
        int bsdfSpec = ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR;

        // Handle background
        if ( thisNode.getRayType() == PathRayType.ENVIRONMENT ) {
            // Check for  weighting
            double weight = 1;
            double cr;
            double cl;
            boolean doWeight = true;

            if ( thisNode.getDepth() <= 1 ) {   // do not weight direct light
                doWeight = false;
            }

            if ( config.reflectionSampling == RayTracingSamplingMode.CLASSICAL_SAMPLING ) {
                doWeight = false;
            }

            if ( !config.backgroundSampling ) {
                doWeight = false;
            }

            if ( doWeight ) {
                cl = config.nextEventSamples *
                     config.samplerConfig.neSampler.evalPDF(camera, thisNode.previous(), thisNode, epsilon);
                cl = MultipleImportanceSampling.power(cl);
                cr = usedScatterSamples * thisNode.getPdfFromPrev();
                cr = MultipleImportanceSampling.power(cr);
                weight = MultipleImportanceSampling.weight(cr, cl);
            }

            Vector3Dd position = thisNode.previous().hit.getPoint();
            result = RpkBackground.backgroundRadiance(sceneBackground, position, thisNode.getInDirF(), null);

            result = result.multiply((double)weight);
        } else {
            // Handle non-background
            // The emitting material of the hit, null without material or emission
            PhongMaterial thisMaterial = thisNode.hit.getMaterial();
            PhongMaterial thisEdf = thisMaterial != null && thisMaterial.hasEmission() ? thisMaterial : null;

            result = new ColorRgb(0.0, 0.0, 0.0);

            // Stored radiance
            if ( (readout == StorageReadout.READ_NOW) && (config.siStorage.flags != 0) ) {
                // Add the stored radiance being emitted from the patch
                if ( radianceMethod.className == RadianceMethodAlgorithm.PHOTON_MAP ) {
                    PhotonMapRadianceMethod photonMapMethod = (PhotonMapRadianceMethod)radianceMethod;
                    if ( config.radMode == RayTracingRadMode.STORED_PHOTON_MAP ) {
                        // Check if the distance to the previous point is big enough
                        // otherwise we need more scattering...
                        double dist2 = thisNode.hit.getPoint().distanceSquared(thisNode.previous().hit.getPoint());

                        if ( dist2 > PHOTON_MAP_MIN_DIST2 ) {
                            radiance = photonMapMethod.getNodeGRadiance(thisNode, epsilon);
                            // This does not include Le (self emitted light)
                        } else {
                            radiance = new ColorRgb(0.0, 0.0, 0.0);
                            readout = StorageReadout.SCATTER; // This ensures extra scattering, direct light and c-map
                        }
                    } else {
                        radiance = photonMapMethod.getNodeGRadiance(thisNode, epsilon);
                        // This does not include Le (self emitted light)
                    }
                } else {
                    // Other radiosity method
                    double[] u = new double[1];
                    double[] v = new double[1];

                    // (u, v) coordinates of intersection point
                    Vector3Dd position = thisNode.hit.getPoint();
                    thisNode.hit.getPatch().uv(position, u, v);

                    radiance = radianceMethod.getRadiance(
                        camera, thisNode.hit.getPatch(), u[0], v[0], thisNode.getInDirF(), smoothShading, epsilon);

                    // This includes Le diffuse, subtraction first and handle total emitted later (possibly weighted)
                    ColorRgb diffEmit;

                    if ( thisEdf == null ) {
                        diffEmit = new ColorRgb();
                        diffEmit = new ColorRgb(0.0, 0.0, 0.0);
                    } else {
                        boolean[] shadingPointOk = {false};
                        SurfaceShadingPoint thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
                        if ( !shadingPointOk[0] ) {
                            diffEmit = new ColorRgb(0.0, 0.0, 0.0);
                        } else {
                            diffEmit = new ColorRgb(thisEdf.emissionEvaluate(thisShadingPoint, thisNode.getInDirF(), ScatteringComponent.REFLECTION_DIFFUSE, null));
                        }
                    }

                    radiance = radiance.subtract(diffEmit);
                }

                result = result.add(radiance);

            } // Done: Stored radiance, no self emitted light included!

            // Stored caustic maps
            if ( (config.radMode == RayTracingRadMode.STORED_PHOTON_MAP) && readout == StorageReadout.SCATTER ) {
                PhotonMapRadianceMethod photonMapMethod = (PhotonMapRadianceMethod)radianceMethod;
                radiance = photonMapMethod.getNodeCRadiance(thisNode, epsilon);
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
                smoothShading, epsilon);
            result = result.add(radiance);

            // Emitted Light
            if ( config.radMode == RayTracingRadMode.STORED_PHOTON_MAP
                && radianceMethod.className == RadianceMethodAlgorithm.PHOTON_MAP
                && (readout == StorageReadout.READ_NOW)
                && !(config.siStorage.DoneThisBounce(thisNode.previous())) ) {
                // Check if Le would contribute to a caustic
                // Caustic contribution: (E...(D|G)...?L) with ? some specular bounce
                edfFlags = 0;
            }

            if ( (thisEdf != null) && (edfFlags != 0) ) {
                double weight;
                double cr;
                double cl;
                ColorRgb col;
                boolean doWeight = true;

                if ( thisNode.getDepth() <= 1 ) {
                    doWeight = false;
                }

                if ( config.reflectionSampling == RayTracingSamplingMode.CLASSICAL_SAMPLING ) {
                    doWeight = false;
                }

                if ( config.reflectionSampling == RayTracingSamplingMode.PHOTON_MAP_SAMPLING
                  && thisNode.getDepth() > 1
                  && ( (thisNode.previous().getUsedComponents() & bsdfSpec) != 0 ) ) {
                    // Perfect Specular scatter, no weighting
                    doWeight = false;
                }

                if ( doWeight ) {
                    cl = config.nextEventSamples *
                         config.samplerConfig.neSampler.evalPDF(camera, thisNode.previous(), thisNode, epsilon);
                    cl = MultipleImportanceSampling.power(cl);
                    cr = usedScatterSamples * thisNode.getPdfFromPrev();
                    cr = MultipleImportanceSampling.power(cr);

                    weight = MultipleImportanceSampling.weight(cr, cl);
                } else {
                    // We do not do N.E.E. from the eye !
                    weight = 1;
                }

                if ( thisEdf == null ) {
                    col = new ColorRgb();
                    col = new ColorRgb(0.0, 0.0, 0.0);
                } else {
                    boolean[] shadingPointOk = {false};
                    SurfaceShadingPoint thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
                    if ( !shadingPointOk[0] ) {
                        col = new ColorRgb(0.0, 0.0, 0.0);
                    } else {
                        col = new ColorRgb(thisEdf.emissionEvaluate(thisShadingPoint, thisNode.getInDirF(), edfFlags, null));
                    }
                }

                result = result.addScaled((double)weight, col);
            }
        }

        return result;
    }

    private static ColorRgb calcPixel(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        int nx,
        int ny,
        StochasticRaytracerCallbackData callbackData)
    {
        StochasticRaytracingConfiguration config = callbackData.config;
        RadianceMethod radianceMethod = callbackData.radianceMethod;
        boolean smoothShading = callbackData.smoothShading;
        SimpleRaytracingPathNode eyeNode = new SimpleRaytracingPathNode();
        SimpleRaytracingPathNode pixelNode = new SimpleRaytracingPathNode();
        double[] x1 = new double[1];
        double[] x2 = new double[1];
        ColorRgb col;
        ColorRgb result = new ColorRgb();
        StratifiedSampling2D stratified = new StratifiedSampling2D(config.samplesPerPixel);

        result = new ColorRgb(0.0, 0.0, 0.0);

        // Frame coherent & correlated sampling
        if ( config.doFrameCoherent != 0 || config.doCorrelatedSampling != 0 ) {
            if ( config.doCorrelatedSampling != 0 ) {
                // Correlated : start each pixel with same seed
                Rand48.srand48(config.baseSeed);
            }
            Rand48.drand48(); // (randomize seed, gives new seed for uncorrelated sampling)
            config.seedConfig.save(0);
        }

        // Calc pixel data

        // Sample eye node
        config.samplerConfig.pointSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, null, eyeNode, 0, 0, Numeric.EPSILON);
        ((PixelSampler)config.samplerConfig.dirSampler).SetPixel(camera, nx, ny, null);

        eyeNode.attach(pixelNode);

        // Stratified sampling of the pixel
        for ( int i = 0; i < config.samplesPerPixel; i++ ) {
            stratified.sample(x1, x2, config.getSampleSequence());

            if ( config.samplerConfig.dirSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, eyeNode, pixelNode, x1[0], x2[0], Numeric.EPSILON)
                 && ((pixelNode.getRayType() != PathRayType.ENVIRONMENT) || (config.backgroundDirect)) ) {
                pixelNode.assignBsdfAndNormal();

                // Frame coherent & correlated sampling
                if ( config.doFrameCoherent != 0 || config.doCorrelatedSampling != 0 ) {
                    config.seedConfig.save(pixelNode.getDepth());
                }

                col = stochasticRaytracerGetRadiance(
                    camera,
                    sceneQuery,
                    sceneSceneQueryWorkspace,
                    sceneBackground,
                    pixelNode,
                    config,
                    config.initialReadout,
                    config.samplesPerPixel,
                    radianceMethod,
                    smoothShading, Numeric.EPSILON);

                // Frame coherent & correlated sampling
                if ( config.doFrameCoherent != 0 || config.doCorrelatedSampling != 0 ) {
                    config.seedConfig.Restore(pixelNode.getDepth());
                }

                // col represents the radiance reflected towards the eye
                // in the pixel sampled point.

                // Account for pixel sampling
                col = col.multiply((double)(pixelNode.getGeometricFactor() / pixelNode.getPdfFromPrev()));
                result = result.add(col);
            }
        }

        // We have now the FLUX for the pixel (x N), convert it to radiance
        double factor = (ScreenBuffer.computeFluxToRadFactor(camera, nx, ny, Numeric.EPSILON) / (double)config.samplesPerPixel);

        result = result.multiply((double)factor);
        if ( config.screen != null ) {
            config.screen.add(nx, ny, result);
        }

        // Frame coherent & correlated sampling
        if ( config.doFrameCoherent != 0 || config.doCorrelatedSampling != 0 ) {
            config.seedConfig.Restore(0);
        }

        return result;
    }
}
