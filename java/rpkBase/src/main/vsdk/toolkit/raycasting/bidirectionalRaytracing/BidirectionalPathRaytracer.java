package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;

import java.util.ArrayList;
import java.util.Locale;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.mathCore.numericalAnalysis.monteCarlo.StratifiedSampling2D;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.render.ImageOutputTarget;
import vsdk.toolkit.raycasting.common.BsdfComp;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.RayTools;
import vsdk.toolkit.raycasting.common.RayTracer;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.raytracing.BsdfSampler;
import vsdk.toolkit.raycasting.raytracing.EyeSampler;
import vsdk.toolkit.raycasting.raytracing.PixelSampler;
import vsdk.toolkit.raycasting.raytracing.SampleConnectionFlags;
import vsdk.toolkit.raycasting.raytracing.Sampler;
import vsdk.toolkit.raycasting.raytracing.SamplerConfig;
import vsdk.toolkit.raycasting.raytracing.ScreenIterate;
import vsdk.toolkit.scene.builder.ScreenBuffer;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public final class BidirectionalPathRaytracer extends RayTracer {
    private static final int STRINGS_SIZE = 300;
    private static String name = "Bidirectional Path Tracing";
    private BidirectionalPathTracingState bidirectionalPathState;
    private LightList lightList;

    private static BsdfComp copyBsdfComp(BsdfComp source) {
        BsdfComp copy = new BsdfComp();

        if ( source == null ) {
            return copy;
        }

        ColorRgb[] src = source.asArray();
        ColorRgb[] dst = copy.asArray();

        for ( int i = 0; i < src.length && i < dst.length; i++ ) {
            dst[i] = new ColorRgb(src[i].getR(), src[i].getG(), src[i].getB());
        }

        return copy;
    }

    private static void assignBsdfComp(BsdfComp destination, BsdfComp source) {
        if ( destination == null || source == null ) {
            return;
        }

        ColorRgb[] src = source.asArray();
        ColorRgb[] dst = destination.asArray();

        for ( int i = 0; i < src.length && i < dst.length; i++ ) {
            dst[i] = new ColorRgb(src[i].getR(), src[i].getG(), src[i].getB());
        }
    }

    public BidirectionalPathRaytracer(
        BidirectionalPathTracingState inBidirectionalPathState,
        LightList inLightList)
    {
        bidirectionalPathState = inBidirectionalPathState;
        lightList = inLightList;
    }

    @Override
    public void defaults() {
        // Defaults are owned by the caller-provided BidirectionalPathTracingState instance.
    }

    @Override
    public String getName() {
        return name;
    }

    @Override
    public void initialize(ArrayList<Patch> lightPatches) {
        // mainInitApplication the light list
        lightList = new LightList(lightPatches);
    }

    /**
    Raytrace the current scene as seen with the current camera. If fp
    is not a nullptr pointer, write the ray traced image to the file
    pointed to by 'fp'
    */
    @Override
    public void
    execute(
        ImageOutputTarget ip,
        Scene scene,
        RadianceMethod radianceMethod,
        ToneMappingContext toneMapOptions,
        boolean smoothShading,
        boolean backfaceCulling,
        double epsilon)
    {
        // Install the samplers to be used in the state
        BidirectionalPathTracingConfiguration config = new BidirectionalPathTracingConfiguration();
        config.toneMapOptions = toneMapOptions;
        if ( config.toneMapOptions == null ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "BidirectionalPathRaytracer::execute", "Tone mapping context not provided");
        }

        // Copy base config (so that rendering is independent of GUI)
        config.baseConfig = new BidirectionalPathRaytracerConfig();
        config.baseConfig.copyFrom(bidirectionalPathState.baseConfig);
        config.baseConfig.totalSamples =
                (long)bidirectionalPathState.baseConfig.samplesPerPixel * (int)scene.camera.getViewportXSize() * (int)scene.camera.getViewportYSize();

        config.dBuffer = null;

        // Eye and light path sampling config
        config.eyeConfig.pointSampler = new EyeSampler();
        config.eyeConfig.dirSampler = new PixelSampler();
        config.eyeConfig.surfaceSampler = new BsdfSampler();
        config.eyeConfig.surfaceSampler.SetComputeFromNextPdf(true);
        config.eyeConfig.surfaceSampler.SetComputeBsdfComponents(bidirectionalPathState.baseConfig.useSpars != 0);

        if ( bidirectionalPathState.baseConfig.sampleImportantLights != 0 ) {
            config.eyeConfig.neSampler = new ImportantLightSampler(lightList);
        } else {
            config.eyeConfig.neSampler = new UniformLightSampler(lightList);
        }

        config.eyeConfig.minDepth = bidirectionalPathState.baseConfig.minimumPathDepth;

        if ( bidirectionalPathState.baseConfig.maximumEyePathDepth < 1 ) {
            System.err.printf("Maximum Eye Path Length too small (<1), using 1\n");
            config.eyeConfig.maxDepth = 1;
        } else {
            config.eyeConfig.maxDepth = bidirectionalPathState.baseConfig.maximumEyePathDepth;
        }

        config.lightConfig.pointSampler = new UniformLightSampler(lightList);
        config.lightConfig.dirSampler = new LightDirSampler();
        config.lightConfig.surfaceSampler = new BsdfSampler();
        config.lightConfig.surfaceSampler.SetComputeFromNextPdf(true);
        config.lightConfig.surfaceSampler.SetComputeBsdfComponents(bidirectionalPathState.baseConfig.useSpars != 0);

        config.lightConfig.minDepth = bidirectionalPathState.baseConfig.minimumPathDepth;
        config.lightConfig.maxDepth = bidirectionalPathState.baseConfig.maximumLightPathDepth;
        config.lightConfig.neSampler = null; // eyeSampler ?

        final CameraRaySampler raySampler = new CameraRaySampler(scene.camera);
        config.screen = new ScreenBuffer(null, raySampler, config.toneMapOptions);
        config.screen.setFactor(1.0); // We're storing plain radiance

        config.eyePath = null;
        config.lightPath = null;

        // SPaR configuration

        LeSpar leSpar = null;
        LDSpar ldSpar = null;

        if ( bidirectionalPathState.baseConfig.useSpars != 0 ) {
            SparConfig sc = config.sparConfig;

            sc.baseConfig = config.baseConfig; // Share base config options

            config.sparList = new SparList();

            leSpar = new LeSpar();
            ldSpar = new LDSpar();

            sc.leSpar = leSpar;
            sc.ldSpar = ldSpar;
            sc.radianceMethod = radianceMethod;
            sc.camera = raySampler;
            sc.smoothShading = smoothShading;
            sc.epsilon = epsilon;

            leSpar.init(sc, radianceMethod);
            ldSpar.init(sc, radianceMethod);

            config.sparList.addFirst(leSpar);
            config.sparList.addFirst(ldSpar);
        }

        if ( bidirectionalPathState.saveSubsequentImages != 0 ) {
            doBptAndSubsequentImages(raySampler, scene.getSceneQuery(), scene.getSceneQueryWorkspace(), scene.background, config);
        } else if ( config.baseConfig.doDensityEstimation != 0 ) {
            doBptDensityEstimation(raySampler, scene.getSceneQuery(), scene.getSceneQueryWorkspace(), scene.background, config, epsilon);
        } else if ( bidirectionalPathState.baseConfig.progressiveTracing == 0 ) {
            ScreenIterate.sequential(
                raySampler,
                scene.getSceneQuery(),
                scene.getSceneQueryWorkspace(),
                scene.background,
                BidirectionalPathRaytracer::bpCalcPixel,
                config,
                config.toneMapOptions);
        } else {
            ScreenIterate.progressive(
                raySampler,
                scene.getSceneQuery(),
                scene.getSceneQueryWorkspace(),
                scene.background,
                BidirectionalPathRaytracer::bpCalcPixel,
                config,
                config.toneMapOptions);
        }

        config.screen.render();

        if ( ip != null ) {
            config.screen.writeFile(ip);
        }

        bidirectionalPathState.lastScreen = config.screen;

        if ( bidirectionalPathState.baseConfig.useSpars != 0 ) {
            config.sparList = null;
            leSpar = null;
            ldSpar = null;
        }

        config.eyeConfig.pointSampler = null;
        config.eyeConfig.dirSampler = null;
        config.eyeConfig.surfaceSampler = null;
        config.eyeConfig.neSampler = null;
        config.lightConfig.pointSampler = null;
        config.lightConfig.dirSampler = null;
        config.lightConfig.surfaceSampler = null;

        if ( config.dBuffer != null ) {
            config.dBuffer = null;
        }

        config.baseConfig = null;
    }

    @Override
    public boolean saveImage(ImageOutputTarget imageOutputTarget) {
        if ( imageOutputTarget != null && bidirectionalPathState.lastScreen != null ) {
            bidirectionalPathState.lastScreen.sync();
            bidirectionalPathState.lastScreen.writeFile(imageOutputTarget);
            return true;
        } else {
            return false;
        }
    }

    @Override
    public void terminate() {
        bidirectionalPathState.lastScreen = null;
        if ( lightList != null ) {
            lightList = null;
        }
    }

    private static boolean spikeCheck(ColorRgb color) {
        double colAvg = color.average();

        if ( colAvg > 60000 /* Aaaaaaarrrrggggghh */) {
            System.out.printf("Spike\n");
            return true;
        }

        if ( colAvg < 0 ) {
            System.out.printf("Negative");
            return true;
        }

        return false;
    }

    private static void
    addWithSpikeCheck(
        BidirectionalPathTracingConfiguration config,
        BiPath path,
        int nx,
        int ny,
        double pixX,
        double pixY,
        ColorRgb f,
        double epsilon)
    {
        addWithSpikeCheck(config, path, nx, ny, pixX, pixY, f, epsilon, false);
    }

    private static void
    addWithSpikeCheck(
        BidirectionalPathTracingConfiguration config,
        BiPath path,
        int nx,
        int ny,
        double pixX,
        double pixY,
        ColorRgb f,
        double epsilon,
        boolean radSample)
    {
        if ( config.baseConfig.doDensityEstimation != 0 ) {
            ScreenBuffer rs;
            ScreenBuffer ds;
            DensityBuffer db;
            double baseSize;

            if ( radSample ) {
                rs = config.ref2;
                ds = config.dest2;
                db = config.dBuffer2;
                baseSize = 1.5;
            } else {
                rs = config.ref;
                ds = config.dest;
                db = config.dBuffer;
                baseSize = 5.0;
            }

            if ( config.deStoreHits && db != null ) {
                db.add(pixX, pixY, f, epsilon);
            } else {
                // Now splat directly into the dest screen
                Vector2Dd center = new Vector2Dd();
                ColorRgb g = new ColorRgb();

                // Get the center:
                center = center.withX(pixX);
                center = center.withY(pixY);

                // Convert f into DE quantities
                double factor = rs.getPixXSize() * rs.getPixYSize()
                    * (double)config.baseConfig.totalSamples;

                if ( f.average() > epsilon ) {
                    g = f.multiply(factor); // Undo part of flux to rad factor

                    config.kernel.varCover(center, g, rs, ds,
                        (int)config.baseConfig.totalSamples, config.scaleSamples,
                        epsilon,
                        baseSize);
                }
                return;
            }
        }

        if ( config.baseConfig.eliminateSpikes != 0 ) {
            if ( !spikeCheck(f) ) {
                config.screen.add(nx, ny, f);
            } else {
                // Wanna see the spikes !
                //  config->screen->Add(config->nx, config->ny, f);
            }
        } else {
            config.screen.add(nx, ny, f);
        }
    }

    private static void
    handlePathX0(
        CameraRaySampler camera,
        RpkBackground sceneBackground,
        BidirectionalPathTracingConfiguration config,
        BiPath path,
        double epsilon)
    {
        // The emitting material where the eye path ends, null without material or emission
        PhongMaterial endingMaterial = path.eyeEndNode.hit.getMaterial();
        PhongMaterial endingEdf = endingMaterial != null && endingMaterial.hasEmission() ? endingMaterial : null;
        boolean endingInEnvironment = path.eyeEndNode.getRayType() == PathRayType.ENVIRONMENT;
        boolean hasEnvironmentBackground = endingInEnvironment && sceneBackground != null;
        ColorRgb oldBsdfEval = new ColorRgb();
        ColorRgb f;
        ColorRgb fRad = new ColorRgb();
        BsdfComp oldBsdfComp;
        double factor;
        double pdfLNE;
        double oldPdfLNE;
        double oldPDFLightEval;
        double oldPDFDirEval;
        double oldRRPDFLightEval;
        double oldRRPDFDirEval;
        double[] pdf = new double[] {1.0};
        double[] weight = new double[] {1.0};
        SimpleRaytracingPathNode eyePrevNode;
        SimpleRaytracingPathNode eyeEndNode;

        if ( path.eyeSize > config.baseConfig.maximumPathDepth ) {
            return;
        }

        if ( endingEdf != null || hasEnvironmentBackground || config.baseConfig.useSpars != 0 ) {
            eyeEndNode = path.eyeEndNode;

            // Store the Bsdf and PDF evaluations that will be overwritten
            // by other values needed to compute the contribution

            eyePrevNode = eyeEndNode.previous(); // Always != nullptr

            oldBsdfEval = new ColorRgb(eyeEndNode.getBsdfEval().getR(), eyeEndNode.getBsdfEval().getG(), eyeEndNode.getBsdfEval().getB());
            oldBsdfComp = copyBsdfComp(eyeEndNode.bsdfComp);
            oldPDFLightEval = eyeEndNode.getPdfFromNext();

            oldPDFDirEval = eyePrevNode.getPdfFromNext();

            oldRRPDFLightEval = eyeEndNode.getRrPdfFromNext();
            oldRRPDFDirEval = eyePrevNode.getRrPdfFromNext();

            oldPdfLNE = path.pdfLNE;

            // Fill in new values
            eyeEndNode.bsdfComp.Clear();

            if ( endingEdf != null ) {
                // Landed on a light : fill in values for BPT
                if ( endingEdf == null ) {
                    eyeEndNode.setBsdfEval(new ColorRgb(0.0, 0.0, 0.0));
                } else {
                    boolean[] shadingPointOk = {false};
                    SurfaceShadingPoint endShadingPoint = eyeEndNode.hit.shadingPoint(shadingPointOk, epsilon);
                    if ( !shadingPointOk[0] ) {
                        eyeEndNode.setBsdfEval(new ColorRgb(0.0, 0.0, 0.0));
                    } else {
                        eyeEndNode.setBsdfEval(new ColorRgb(endingEdf.emissionEvaluate(endShadingPoint, eyeEndNode.getInDirF(), ScatteringComponent.ALL, null)));
                    }
                }
                eyeEndNode.bsdfComp.Fill(eyeEndNode.getBsdfEval(),
                    ScatteringComponent.REFLECTION_DIFFUSE);

                if ( config.lightConfig.maxDepth > 0 ) {
                    eyeEndNode.setPdfFromNext(config.lightConfig.pointSampler.evalPDF(camera, null, eyeEndNode, epsilon));
                    eyeEndNode.setRrPdfFromNext(1.0); // Light point: no Russian R.
                } else {
                    // Impossible to generate light point with a light sub path
                    eyeEndNode.setPdfFromNext(0.0);
                    eyeEndNode.setRrPdfFromNext(0.0);
                }

                if ( config.lightConfig.maxDepth > 1 ) {
                    eyePrevNode.setPdfFromNext(
                        config.lightConfig.dirSampler.evalPDF(camera, eyeEndNode, eyePrevNode, epsilon));
                    eyePrevNode.setRrPdfFromNext(1.0);
                } else {
                    eyePrevNode.setPdfFromNext(0.0);
                    eyePrevNode.setRrPdfFromNext(0.0);
                }

                // Compute
                if ( (config.baseConfig.sampleImportantLights != 0) && (config.lightConfig.maxDepth > 0)
                    && (path.eyeSize > 2) ) {
                    pdfLNE = config.eyeConfig.neSampler.evalPDF(camera, eyePrevNode, eyeEndNode, epsilon);
                } else {
                    pdfLNE = eyeEndNode.getPdfFromNext(); // same sampling as light path
                }

                path.pdfLNE = pdfLNE;
            } else if ( hasEnvironmentBackground ) {
                eyeEndNode.setBsdfEval(RpkBackground.backgroundRadiance(
                    sceneBackground,
                    null,
                    eyeEndNode.getInDirF(),
                    null));
                eyeEndNode.bsdfComp.Fill(
                    eyeEndNode.getBsdfEval(),
                    ScatteringComponent.REFLECTION_DIFFUSE);

                eyeEndNode.setPdfFromNext(0.0);
                eyeEndNode.setRrPdfFromNext(0.0);

                eyePrevNode.setPdfFromNext(0.0);
                eyePrevNode.setRrPdfFromNext(0.0);

                path.pdfLNE = 0.0;
            }

            // Path radiance evaluation
            path.geomConnect = 1.0; // Fake connection for X_0 paths

            if ( config.baseConfig.useSpars != 0 ) {
                final SparContribution contribution = config.sparList.handlePath(config.sparConfig, path);
                fRad = contribution.getRadiance();
                f = contribution.getBptRadiance();
                factor = 1.0; // pdf and weight already taken into account
            } else {
                f = path.evalRadiance();
                factor = path.evalPdfAndWeight(config.baseConfig, pdf, weight);
            }

            factor *= (double)config.fluxToRadFactor / (double)config.baseConfig.samplesPerPixel;

            if ( config.baseConfig.useSpars != 0 ) {
                fRad = fRad.multiply(factor);
                addWithSpikeCheck(config, path, config.pixelX, config.pixelY,
                    config.xSample, config.ySample, fRad, epsilon, true);
                f = f.multiply(factor);
                addWithSpikeCheck(config, path, config.pixelX, config.pixelY,
                    config.xSample, config.ySample, f, epsilon, false);
            } else {
                f = f.multiply(factor);
                addWithSpikeCheck(config, path, config.pixelX, config.pixelY,
                    config.xSample, config.ySample, f, epsilon);
            }

            // Restore the Brdf and PDF evaluations
            path.pdfLNE = oldPdfLNE;
            eyeEndNode.setBsdfEval(new ColorRgb(oldBsdfEval.getR(), oldBsdfEval.getG(), oldBsdfEval.getB()));
            assignBsdfComp(eyeEndNode.bsdfComp, oldBsdfComp);
            eyeEndNode.setPdfFromNext(oldPDFLightEval);
            eyePrevNode.setPdfFromNext(oldPDFDirEval);
            eyeEndNode.setRrPdfFromNext(oldRRPDFLightEval);
            eyePrevNode.setRrPdfFromNext(oldRRPDFDirEval);
        }
    }

    private static ColorRgb
    computeNeFluxEstimate(
        CameraRaySampler camera,
        BidirectionalPathTracingConfiguration config,
        BiPath path,
        double epsilon,
        double[] pPdf,
        double[] pWeight,
        ColorRgb[] fRad)
    {
        SimpleRaytracingPathNode eyePrevNode;
        SimpleRaytracingPathNode lightPrevNode;
        ColorRgb oldBsdfL = new ColorRgb();
        ColorRgb oldBsdfE = new ColorRgb();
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
        SimpleRaytracingPathNode eyeEndNode;
        SimpleRaytracingPathNode lightEndNode;

        // Store PDF and BSDF evaluations that will be overwritten
        eyeEndNode = path.eyeEndNode;
        lightEndNode = path.lightEndNode;
        eyePrevNode = eyeEndNode.previous();
        lightPrevNode = lightEndNode.previous();

        oldBsdfL = new ColorRgb(lightEndNode.getBsdfEval().getR(), lightEndNode.getBsdfEval().getG(), lightEndNode.getBsdfEval().getB());
        oldBsdfCompL = copyBsdfComp(lightEndNode.bsdfComp);

        oldBsdfE = new ColorRgb(eyeEndNode.getBsdfEval().getR(), eyeEndNode.getBsdfEval().getG(), eyeEndNode.getBsdfEval().getB());
        oldBsdfCompE = copyBsdfComp(eyeEndNode.bsdfComp);

        oldPdfL = lightEndNode.getPdfFromNext();

        oldRRPdfL = lightEndNode.getRrPdfFromNext();

        if ( lightPrevNode != null ) {
            oldPdfLP = lightPrevNode.getPdfFromNext();
            oldRRPdfLP = lightPrevNode.getRrPdfFromNext();
        }

        oldPdfE = eyeEndNode.getPdfFromNext();
        oldRRPdfE = eyeEndNode.getRrPdfFromNext();

        if ( eyePrevNode != null ) {
            oldPdfEP = eyePrevNode.getPdfFromNext();
            oldRRPdfEP = eyePrevNode.getRrPdfFromNext();
        }

        // Connect the sub-paths
        final Vector3Dd[] dirEL = {path.dirEL};
        path.geomConnect =
            SamplerConfig.pathNodeConnect(camera, eyeEndNode, lightEndNode,
                config.eyeConfig, config.lightConfig,
                SampleConnectionFlags.CONNECT_EL | SampleConnectionFlags.CONNECT_LE | SampleConnectionFlags.FILL_OTHER_PDF,
                epsilon,
                ScatteringComponent.SCATTERING_ALL, ScatteringComponent.SCATTERING_ALL, dirEL);
        path.dirEL = dirEL[0];

        path.dirLE = path.dirEL.multiply(-1.0);

        // Evaluate radiance and pdf and weight
        if ( config.baseConfig.useSpars != 0 ) {
            final SparContribution contribution = config.sparList.handlePath(config.sparConfig, path);
            fRad[0] = contribution.getRadiance();
            f = contribution.getBptRadiance();
        } else {
            f = path.evalRadiance();

            double factor = path.evalPdfAndWeight(config.baseConfig, pPdf, pWeight);
            f = f.multiply(factor); // Flux estimate
        }

        // Restore old values
        lightEndNode.setBsdfEval(new ColorRgb(oldBsdfL.getR(), oldBsdfL.getG(), oldBsdfL.getB()));
        assignBsdfComp(lightEndNode.bsdfComp, oldBsdfCompL);

        eyeEndNode.setBsdfEval(new ColorRgb(oldBsdfE.getR(), oldBsdfE.getG(), oldBsdfE.getB()));
        assignBsdfComp(eyeEndNode.bsdfComp, oldBsdfCompE);

        lightEndNode.setPdfFromNext(oldPdfL);
        lightEndNode.setRrPdfFromNext(oldRRPdfL);

        if ( lightPrevNode != null ) {
            lightPrevNode.setPdfFromNext(oldPdfLP);
            lightPrevNode.setRrPdfFromNext(oldRRPdfLP);
        }

        eyeEndNode.setPdfFromNext(oldPdfE);
        eyeEndNode.setRrPdfFromNext(oldRRPdfE);

        if ( eyePrevNode != null ) {
            eyePrevNode.setPdfFromNext(oldPdfEP);
            eyePrevNode.setRrPdfFromNext(oldRRPdfEP);
        }

        return f;
    }

    /**
    handlePathXx : handle a path with eyeSize >= 2 and
    light size >= 1
    */
    private static void
    handlePathXx(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneWorldSceneQueryWorkspace,
        RpkBackground sceneBackground,
        BidirectionalPathTracingConfiguration config,
        BiPath path,
        double epsilon)
    {
        ColorRgb f;
        ColorRgb fRad = new ColorRgb();
        double oldPdfLNE = 0.0;
        double[] pdf = new double[1];
        double[] weight = new double[1];
        boolean doLNE;
        SimpleRaytracingPathNode newLightNode = new SimpleRaytracingPathNode();
        SimpleRaytracingPathNode oldLightPath = null;
        SimpleRaytracingPathNode oldLightEndNode = null;
        int oldLightSize = 0;

        if ( (path.eyeSize + path.lightSize) > config.baseConfig.maximumPathDepth ) {
            return;
        }

        // Check if we need to sample another light point with
        // importance sampling.

        doLNE = (path.lightSize == 1) && config.baseConfig.sampleImportantLights != 0;

        if ( doLNE ) {
            // Replace the current light path with new importance sampled path
            oldLightPath = path.lightPath;
            oldLightSize = path.lightSize;
            oldLightEndNode = path.lightEndNode;

            path.lightPath = newLightNode;

            newLightNode.setPdfFromPrev(0.0);
            newLightNode.setPdfFromNext(0.0);

            // The C++ port passes drand48() twice as arguments and gcc
            // evaluates function arguments right to left, so the first
            // draw is the x2 parameter and the second one is x1.
            double lneX2 = Rand48.drand48();
            double lneX1 = Rand48.drand48();

            if ( !config.eyeConfig.neSampler.sample(
                camera,
                sceneQuery,
                sceneWorldSceneQueryWorkspace,
                sceneBackground,
                null,
                path.eyeEndNode,
                newLightNode,
                lneX1,
                lneX2, epsilon) ) {
                // No light point sampled, no contribution possible

                path.lightPath = oldLightPath;
                return;
            }

            // Compute the normal sampling pdf for the new path/point
            oldPdfLNE = path.pdfLNE;
            path.pdfLNE = newLightNode.getPdfFromPrev();
            newLightNode.setPdfFromPrev(config.lightConfig.pointSampler.evalPDF(camera, null, newLightNode, epsilon));

            path.lightEndNode = newLightNode;
        }

        if ( RayTools.pathNodesVisible(sceneQuery, sceneWorldSceneQueryWorkspace, path.eyeEndNode, path.lightEndNode, epsilon) ) {
            final ColorRgb[] fRadHolder = new ColorRgb[] {fRad};
            f = computeNeFluxEstimate(camera, config, path, epsilon, pdf, weight, fRadHolder);
            fRad = fRadHolder[0];

            double factor = (double)config.fluxToRadFactor / (double)config.baseConfig.samplesPerPixel;
            f = f.multiply(factor);
            addWithSpikeCheck(config, path, config.pixelX, config.pixelY,
                config.xSample, config.ySample, f, epsilon);

            if ( config.baseConfig.useSpars != 0 ) {
                fRad = fRad.multiply(factor);
                addWithSpikeCheck(config, path, config.pixelX, config.pixelY,
                    config.xSample, config.ySample, fRad, epsilon, true);
            }
        }

        if ( doLNE ) {
            // Restore the current light path
            path.lightPath = oldLightPath;
            path.lightSize = oldLightSize;
            path.lightEndNode = oldLightEndNode;
            path.pdfLNE = oldPdfLNE;
        }
    }

    private static void
    handlePath1X(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        BidirectionalPathTracingConfiguration config,
        BiPath path,
        double epsilon)
    {
        double oldPdfLNE;

        if ( (path.eyeSize + path.lightSize) > config.baseConfig.maximumPathDepth ) {
            return;
        }

        // We don't do light importance sampling for particle tracing paths
        oldPdfLNE = path.pdfLNE;
        path.pdfLNE = config.lightPath.getPdfFromPrev();

        // First we need to determine if the lightEndNode can be seen from
        // the camera. At the same time the pixel hit is computed
        double[] pixX = new double[1];
        double[] pixY = new double[1];
        if ( RayTools.eyeNodeVisible(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            path.eyeEndNode,
            path.lightEndNode,
            pixX,
            pixY, epsilon) ) {
            int[] nx = new int[1];
            int[] ny = new int[1];
            ColorRgb f;
            ColorRgb fRad = new ColorRgb();
            double[] pdf = new double[1];
            double[] weight = new double[1];

            // Visible !
            final ColorRgb[] fRadHolder = new ColorRgb[] {fRad};
            f = computeNeFluxEstimate(camera, config, path, epsilon, pdf, weight, fRadHolder);
            fRad = fRadHolder[0];

            config.screen.getPixel(pixX[0], pixY[0], nx, ny);

            double factor = ScreenBuffer.computeFluxToRadFactor(camera, nx[0], ny[0], epsilon) / (double)config.baseConfig.totalSamples;
            f = f.multiply(factor);

            addWithSpikeCheck(config, path, nx[0], ny[0], pixX[0], pixY[0], f, epsilon);

            if ( config.baseConfig.useSpars != 0 ) {
                fRad = fRad.multiply(factor);
                addWithSpikeCheck(config, path, nx[0], ny[0], pixX[0], pixY[0], fRad, epsilon, true);
            }
        }

        // Restore
        path.pdfLNE = oldPdfLNE;
    }

    private static void
    bpCombinePaths(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        BidirectionalPathTracingConfiguration config,
        double epsilon)
    {
        int eyeSize;
        int lightSize;
        boolean eyeSubPathDone;
        boolean lightSubPathDone;
        SimpleRaytracingPathNode eyeEndNode;
        SimpleRaytracingPathNode lightEndNode;
        SimpleRaytracingPathNode eyePath;
        SimpleRaytracingPathNode lightPath;
        BiPath path = new BiPath();

        eyePath = config.eyePath;
        lightPath = config.lightPath;

        // Compute pdfLNE for the second point in the light path
        if ( config.lightPath != null ) {
            // Single light point get importance sampled, so compute
            // the pdf for it, in order to get correct weights.
            if ( config.baseConfig.sampleImportantLights != 0 && config.lightPath.next() != null ) {
                config.pdfLNE =
                    config.eyeConfig.neSampler.evalPDF(camera, lightPath.next(), lightPath, epsilon);
            } else {
                config.pdfLNE = lightPath.getPdfFromPrev();
            }
        } else {
            config.pdfLNE = 0.0;
        }

        path.eyePath = eyePath;
        path.lightPath = lightPath;
        path.pdfLNE = config.pdfLNE;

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
                path.lightEndNode = null;

                handlePathX0(camera, sceneBackground, config, path, epsilon);
            }

            // Handle lightSize > 0 (with N.E.E.)
            lightSubPathDone = lightPath == null;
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
                    handlePathXx(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, path, epsilon);
                } else {
                    path.eyeSize = eyeSize;
                    path.eyeEndNode = eyeEndNode;
                    path.lightSize = lightSize;
                    path.lightEndNode = lightEndNode;
                    handlePath1X(camera, sceneQuery, sceneSceneQueryWorkspace, config, path, epsilon);
                }

                if ( lightEndNode.ends() ) {
                    lightSubPathDone = true;
                } else {
                    lightSize++;
                    lightEndNode = lightEndNode.next();
                }
            }

            if ( eyeEndNode.ends() ) {
                eyeSubPathDone = true;
            } else {
                eyeSize++;
                eyeEndNode = eyeEndNode.next();
            }
        }
    }

    private static ColorRgb
    bpCalcPixel(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        int nx,
        int ny,
        BidirectionalPathTracingConfiguration config)
    {
        double[] x1 = new double[1];
        double[] x2 = new double[1];
        ColorRgb result = new ColorRgb();
        StratifiedSampling2D stratifiedSampling2D = new StratifiedSampling2D(config.baseConfig.samplesPerPixel);
        SimpleRaytracingPathNode pixNode;
        SimpleRaytracingPathNode nextNode;

        result = new ColorRgb(0.0, 0.0, 0.0);

        // We sample the eye here since it's always the same point
        if ( config.eyePath == null ) {
            config.eyePath = new SimpleRaytracingPathNode();
        }

        config.eyeConfig.pointSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, null, config.eyePath, 0, 0, Numeric.EPSILON);
        ((PixelSampler)config.eyeConfig.dirSampler).SetPixel(camera, nx, ny, null);

        // Provide a node for the pixel sampling
        pixNode = config.eyePath.next();

        if ( pixNode == null ) {
            pixNode = new SimpleRaytracingPathNode();
            config.eyePath.attach(pixNode);
        }

        nextNode = pixNode.next();
        if ( nextNode == null ) {
            nextNode = new SimpleRaytracingPathNode();
            pixNode.attach(nextNode);
        }

        config.pixelX = nx;
        config.pixelY = ny;
        config.fluxToRadFactor = ScreenBuffer.computeFluxToRadFactor(camera, nx, ny, Numeric.EPSILON);

        for ( int i = 0; i < config.baseConfig.samplesPerPixel; i++ ) {
            if ( config.eyeConfig.maxDepth > 1 ) {
                // Generate an eye path
                stratifiedSampling2D.sample(x1, x2);

                config.eyePath.setRayType(PathRayType.STARTS);

                Vector2Dd tmpVec2D = config.screen.getPixelCenter((int)x1[0], (int)x2[0]);
                config.xSample = tmpVec2D.x(); // pix_x + (camera.getPixelWidth() * x1)
                config.ySample = tmpVec2D.y(); // pix_y + (camera.getPixelHeight() * x2)

                if ( config.eyeConfig.dirSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, config.eyePath, pixNode, x1[0], x2[0], Numeric.EPSILON) ) {
                    pixNode.assignBsdfAndNormal();
                    config.eyeConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, Numeric.EPSILON);
                }
            } else {
                config.eyePath.setRayType(PathRayType.STOPS);
            }

            // Generate a light path
            if ( config.lightConfig.maxDepth > 0 ) {
                config.lightPath = config.lightConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config.lightPath, Numeric.EPSILON);
            } else {
                // Normally this is already so, so no delete necessary ?!
                config.lightPath = null;
            }

            // Connect all endpoints and compute contribution
            bpCombinePaths(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, Numeric.EPSILON);
        }

        // Radiance contributions are added to the screen buffer directly
        ColorRgb src;
        if ( config.baseConfig.doDensityEstimation != 0 ) {
            if ( config.dBuffer != null ) {
                src = config.screen.get(nx, ny);
            } else {
                src = config.dest.get(nx, ny);
            }
        } else {
            src = config.screen.get(nx, ny);
        }

        result = new ColorRgb(src.getR(), src.getG(), src.getB());
        return result;
    }

    private void
    doBptAndSubsequentImages(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        BidirectionalPathTracingConfiguration config)
    {
        int maxSamples;
        int nrIterations;
        String format1;
        String format2;

        // Do some trick to render several images, with different
        // number of samples per pixel.

        // Get the highest power of two < number of samples
        nrIterations = (int)(Math.log((double)bidirectionalPathState.baseConfig.samplesPerPixel) /
            Math.log(2.0));
        maxSamples = (int)Math.pow(2.0, nrIterations);

        nrIterations += 1; // First two are 1 and 1

        System.out.printf("nrIter %d, maxSamples %d, origSamples %d\n", nrIterations,
           maxSamples, bidirectionalPathState.baseConfig.samplesPerPixel);

        System.out.printf("Base name '%s'\n", bidirectionalPathState.baseFilename);

        // Numbers are placed after the last point. If
        // no point is given, both ppm.gz and tif images
        // are saved.
        String baseFilename = bidirectionalPathState.baseFilename != null ? bidirectionalPathState.baseFilename : "";
        int lastOcc = baseFilename.lastIndexOf('.');

        if ( lastOcc < 0 ) {
            format1 = baseFilename + "%d.tif";
            format2 = baseFilename + "%d.ppm.gz";
        } else {
            StringBuilder sb = new StringBuilder();
            sb.append(baseFilename, 0, lastOcc);
            sb.append("%d");
            sb.append(baseFilename.substring(lastOcc));
            format1 = sb.toString();
            format2 = "";
        }

        System.out.printf("Format 1 '%s'\n", format1);
        System.out.printf("Format 2 '%s'\n", format2);

        // Now trace the screen several times, each time
        // with twice the number of samples as the previous
        // time. The screen buffer is scaled by 0.5 each iteration

        int currentSamples = 1;
        int totalSamples = 1;

        for ( int i = 0; i < nrIterations; i++ ) {
            // Halve the screen contributions
            if ( i > 0 ) {
                config.screen.scaleRadiance(0.5);
                config.screen.setAddScaleFactor(0.5);
            }

            config.baseConfig.samplesPerPixel = currentSamples;
            config.baseConfig.totalSamples = (long)currentSamples * (int)camera.getViewportXSize() * (int)camera.getViewportYSize();

            ScreenIterate.sequential(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                BidirectionalPathRaytracer::bpCalcPixel,
                config,
                config.toneMapOptions);

            config.screen.render();

            // Save images
            if ( !format1.isEmpty() ) {
                String filename = String.format(Locale.US, format1, totalSamples);
                config.screen.writeFile(filename);
            }
            if ( !format2.isEmpty() ) {
                String filename = String.format(Locale.US, format2, totalSamples);
                config.screen.writeFile(filename);
            }

            if ( i > 0 ) {
                currentSamples *= 2;
            }

            totalSamples += currentSamples;
        }
    }

    private void
    doBptDensityEstimation(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        BidirectionalPathTracingConfiguration config,
        double epsilon)
    {
        String fileName = "";

        // mainInitApplication the screens, one reference one destination
        config.ref = new ScreenBuffer(null, camera, config.toneMapOptions);
        config.dest = new ScreenBuffer(null, camera, config.toneMapOptions);

        config.ref.setFactor(1.0);
        config.dest.setFactor(1.0);

        config.dBuffer = new DensityBuffer(config.ref, config.baseConfig);

        if ( config.baseConfig.useSpars != 0 ) {
            config.ref2 = new ScreenBuffer(null, camera, config.toneMapOptions);
            config.dest2 = new ScreenBuffer(null, camera, config.toneMapOptions);

            config.ref2.setFactor(1.0);
            config.dest2.setFactor(1.0);

            config.dBuffer2 = new DensityBuffer(config.ref2, config.baseConfig);
        } else {
            config.ref2 = null;
            config.dest2 = null;
            config.dBuffer2 = null;
        }

        // First make a run with D.E. to build ref
        config.baseConfig.samplesPerPixel = 1;
        config.baseConfig.totalSamples = (long)(config.baseConfig.samplesPerPixel *
            config.ref.getHRes() * config.ref.getVRes());

        config.deStoreHits = true;

        // Do the run
        ScreenIterate.sequential(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            BidirectionalPathRaytracer::bpCalcPixel,
            config,
            config.toneMapOptions);

        // Now we have a noisy screen in dest and hits in double buffer

        // Density estimation
        config.dBuffer.reconstruct(); // Estimates ref with fixed kernel width
        config.ref.render();

        if ( config.dBuffer2 != null ) {
            config.dBuffer2.reconstruct(); // Estimates ref with fixed kernel width
            config.ref2.render();
        }

        // Now reconstruct the hits using variable kernels
        config.dBuffer.reconstructVariable(config.dest, 5.0);
        config.dest.render();

        if ( config.dBuffer2 != null ) {
            config.dBuffer2.reconstructVariable(config.dest2, 1.5);
            config.dest2.render();
        }

        config.dBuffer = null; // Not needed anymore

        if ( config.dBuffer2 != null ) {
            config.dBuffer2 = null; // Not needed anymore
        }

        // We have a better approximation in dest based on some samples per pixel BPT
        // We will now do subsequent BPT passes, adding the hits directly to dest
        config.deStoreHits = false;

        int numberOfIterations =
            (int)Math.floor(
                Math.log((double)bidirectionalPathState.baseConfig.samplesPerPixel) /
                Math.log(2.0));
        int maxSamples = (int)Math.pow(2.0, numberOfIterations);

        System.out.printf("Doing %d iterations, thus %d samples per pixel\n", numberOfIterations, maxSamples);

        int oldSPP = config.baseConfig.samplesPerPixel; // These were stored
        int newSPP = oldSPP;
        int oldTotalSPP = oldSPP;
        int newTotalSPP = oldTotalSPP + newSPP;

        for ( int i = 1; i <= numberOfIterations; i++ ) {
            System.out.printf("Doing run with %d samples, %d samples already done\n", newSPP, oldTotalSPP);

            // copy dest to ref

            config.ref.copy(config.dest, camera);

            if ( config.ref2 != null ) {
                config.ref2.copy(config.dest2, camera);
            }

            // Rescale dest: nOld / nNew
            config.dest.scaleRadiance((double)oldTotalSPP / (double)newTotalSPP);

            // Set scale factor for added radiance in this run
            config.dest.setAddScaleFactor((double)newSPP / (double)newTotalSPP);

            if ( config.dest2 != null ) {
                // Rescale dest: nOld / nNew
                config.dest2.scaleRadiance((double)oldTotalSPP / (double)newTotalSPP);

                // Set scale factor for added radiance in this run
                config.dest2.setAddScaleFactor((double)newSPP / (double)newTotalSPP);
            }

            // Set current vars
            config.baseConfig.samplesPerPixel = newSPP;
            config.baseConfig.totalSamples = (long)(config.baseConfig.samplesPerPixel *
                config.ref.getHRes() * config.ref.getVRes());

            config.scaleSamples = newTotalSPP; // Base kernel size on total #s/pix

            // Iterate screen : nNew - nOld, using an appropriate scale factor

            ScreenIterate.sequential(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                BidirectionalPathRaytracer::bpCalcPixel,
                config,
                config.toneMapOptions);

            // Render screen & write

            config.dest.render();
            fileName = String.format(Locale.US, "deScreen%d.ppm.gz", newTotalSPP);

            if ( config.dest2 != null ) {
                config.dest2.render();
                fileName = String.format(Locale.US, "de2Screen%d.ppm.gz", newTotalSPP);

                // Merge two images (just add!) into screen
                config.screen.merge(config.dest, config.dest2, camera);
                config.screen.render();
                fileName = String.format(Locale.US, "deMRGScreen%d.ppm.gz", newTotalSPP);
            } else {
                config.screen.copy(config.dest, camera);
            }

            // Update vars
            newSPP = newSPP * 2;
            oldTotalSPP = newTotalSPP;
            newTotalSPP = oldTotalSPP + newSPP;
        }

        config.dest = null;
        config.ref = null;
        if ( config.ref2 != null ) {
            config.ref2 = null;
        }
        if ( config.dest2 != null ) {
            config.dest2 = null;
        }

        if ( fileName.length() > STRINGS_SIZE ) {
            fileName = fileName.substring(0, STRINGS_SIZE);
        }
    }
}
