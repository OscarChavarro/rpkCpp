package vsdk.toolkit.app;

import vsdk.toolkit.app.options.GeneralOptions;
import vsdk.toolkit.app.options.RpkCommandLine;
import vsdk.toolkit.galerkin.DiscontinuityMeshingRadianceMethod;
import vsdk.toolkit.galerkin.GalerkinRadianceMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.io.geometry.mgf.MgfReaderConfiguration;
import vsdk.toolkit.scene.builder.MgfRpkSceneBuilder;
import vsdk.toolkit.raycasting.bidirectionalRaytracing.BidirectionalPathTracingState;
import vsdk.toolkit.raycasting.bidirectionalRaytracing.LightList;
import vsdk.toolkit.raycasting.common.RayTracer;
import vsdk.toolkit.raycasting.photonMap.PhotonMapConfig;
import vsdk.toolkit.raycasting.photonMap.PhotonMapState;
import vsdk.toolkit.raycasting.simple.RayMatterState;
import vsdk.toolkit.raycasting.stochasticRaytracing.ElementHierarchyState;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRadiosityBasisState;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRayTracingState;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRelaxation;
import vsdk.toolkit.render.jogl.visualDebugTools.GlutDebugState;
import vsdk.toolkit.render.jogl.visualDebugTools.GlutDebugTools;
import vsdk.toolkit.render.jogl.visualDebugTools.GlutDebugToolsModel;
import vsdk.toolkit.scene.builder.PatchClusterOctreeNode;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.RpkVertex;
import vsdk.toolkit.environment.geometry.elements.VertexCompareFlags;
import vsdk.toolkit.common.color.toneMapping.FerwerdaToneMap;
import vsdk.toolkit.common.color.toneMapping.LightnessToneMap;
import vsdk.toolkit.common.color.toneMapping.RevisedTumblinRushmeierToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.common.color.toneMapping.TumblinRushmeierToneMap;
import vsdk.toolkit.common.color.toneMapping.WardToneMap;
import vsdk.toolkit.options.RpkConfiguration;

public class RpkApplication {
    // MGF initial material context: faces read before any material is
    // selected get no material (a null PhongMaterial)
    private static final String INITIAL_MATERIAL_NAME = "(default)";
    private static final boolean INITIAL_MATERIAL_SIDED = false;
    private static final String INITIAL_TONE_MAP_NAME = "Lightness";
    private final RpkCommandLine commandLine;
    private int imageOutputWidth;
    private int imageOutputHeight;
    private Scene scene;
    private MgfReaderConfiguration mgfConfiguration;
    private MgfRpkSceneBuilder mgfSceneBuilder;
    private RadianceMethod selectedRadianceMethod;
    private ToneMap selectedToneMap;
    private ToneMappingContext toneMapOptions;
    private RpkConfiguration renderOptions;
    private RayTracer rayTracer;

    public RpkApplication(double epsilon) {
        imageOutputWidth = 0;
        imageOutputHeight = 0;
        selectedRadianceMethod = null;
        selectedToneMap = null;
        toneMapOptions = new ToneMappingContext(epsilon);
        rayTracer = null;

        commandLine = new RpkCommandLine();
        scene = new Scene();
        mgfConfiguration = new MgfReaderConfiguration();
        mgfSceneBuilder = new MgfRpkSceneBuilder(epsilon);
        renderOptions = new RpkConfiguration();
    }

    /**
Global initializations
*/
    private static void mainInitApplication() {
        // Default vertex compare flags: both location and normal is relevant. Two
        // vertices without normal, but at the same location, are to be considered
        // different
        RpkVertex.setCompareFlags(VertexCompareFlags.VERTEX_COMPARE_LOCATION | VertexCompareFlags.VERTEX_COMPARE_NORMAL);
    }

    private void selectToneMapByName(String name) {
        ToneMap newMap;

        if ( "TumblinRushmeier".equals(name) ) {
            newMap = new TumblinRushmeierToneMap();
        }
        else if ( "Ward".equals(name) ) {
            newMap = new WardToneMap();
        }
        else if ( "RevisedTR".equals(name) ) {
            newMap = new RevisedTumblinRushmeierToneMap();
        }
        else if ( "Ferwerda".equals(name) ) {
            newMap = new FerwerdaToneMap();
        }
        else {
            newMap = new LightnessToneMap();
        }

        selectedToneMap = newMap;
        ToneMap.setActiveToneMap(selectedToneMap);
        newMap.init(toneMapOptions);
    }

    /**
    Sets the state of the program from the command line options, in the order
    that keeps the defaults of each module: the radiance method is created
    before its options are applied, as the stochastic relaxation methods set
    their defaults when they are created
    */
    private void applyOptions(
        double epsilon,
        StochasticRelaxation stochasticRelaxationState,
        ElementHierarchyState elementHierarchyState,
        StochasticRadiosityBasisState stochasticRadiosityBasisState,
        PhotonMapState photonMapState,
        PhotonMapConfig photonMapConfig,
        RayMatterState rayMatterState,
        BidirectionalPathTracingState bidirectionalPathState,
        StochasticRayTracingState stochasticRayTracingState)
    {
        final GeneralOptions general = commandLine.getGeneralOptions();
        mgfConfiguration.setSingleSided(general.isForceOneSided());
        mgfConfiguration.setLightQuarterCircleDivs(general.getLightQuarterCircleDivs());
        mgfConfiguration.setReflectorQuarterCircleDivs(general.getReflectorQuarterCircleDivs());
        mgfSceneBuilder.getMaterialConverter().setMonochrome(general.isMonochrome());
        scene.setAccelerationMethod(general.getSceneAcceleration());
        imageOutputWidth = general.getWidth();
        imageOutputHeight = general.getHeight();

        commandLine.getRenderOptions().applyTo(renderOptions);
        commandLine.getToneMapOptions().applyTo(toneMapOptions, epsilon);
        commandLine.getCameraOptions().applyTo(scene.camera, imageOutputWidth, imageOutputHeight);

        selectedRadianceMethod = Radiance.createRadianceMethod(
            general.getRadianceMethod(),
            stochasticRelaxationState,
            elementHierarchyState,
            stochasticRadiosityBasisState,
            photonMapState,
            photonMapConfig);
        switch ( general.getRadianceMethod() ) {
            case DISCONTINUITY_MESHING:
                ((DiscontinuityMeshingRadianceMethod)selectedRadianceMethod).setConfiguration(
                    commandLine.getDiscontinuityMeshingOptions().createConfiguration(general.getThreads()));
                break;
            case STOCHASTIC_JACOBI:
                commandLine.getStochasticJacobiOptions().applyTo(stochasticRelaxationState, elementHierarchyState);
                break;
            case RANDOM_WALK:
                commandLine.getRandomWalkOptions().applyTo(stochasticRelaxationState);
                break;
            case PHOTON_MAP:
                commandLine.getPhotonMapOptions().applyTo(photonMapState);
                break;
            default: {
                // The solver chooses its gathering strategy from --galerkin-clustering when initialized
                GalerkinState galerkinState = ((GalerkinRadianceMethod)selectedRadianceMethod).getSolver().getState();
                galerkinState.setNumberOfThreads(general.getThreads());
                commandLine.getGalerkinOptions().applyTo(galerkinState);
                break;
            }
        }

        switch ( general.getRaytracingMethod() ) {
            case RAY_MATTING:
                commandLine.getRayMattingOptions().applyTo(rayMatterState);
                break;
            case STOCHASTIC_RAYTRACING:
                commandLine.getStochasticRaytracingOptions().applyTo(stochasticRayTracingState);
                break;
            case BIDIRECTIONAL_PATH_TRACING:
                commandLine.getBidirectionalPathTracingOptions().applyTo(bidirectionalPathState);
                break;
            default:
                break;
        }
        stochasticRayTracingState.setRandomWalkFinalThreads(general.getThreads());
    }

    private void mainCreateOffscreenCanvasWindow() {
        // Set correct outputImageWidth and outputImageHeight for the camera
        scene.camera.updateViewportResize(imageOutputWidth, imageOutputHeight);
    }

    private void executeRendering(
        RayMatterState rayMatterState,
        BidirectionalPathTracingState bidirectionalPathState,
        StochasticRayTracingState stochasticRayTracingState,
        LightList[] lightList,
        double epsilon)
    {
        // Create the window in which to render (canvas window)
        mainCreateOffscreenCanvasWindow();

        rayTracer = Raytrace.rayTraceCreate(
            scene,
            toneMapOptions,
            commandLine.getGeneralOptions().getRaytracerName(),
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState,
            lightList);

        Batch.batchExecuteRadianceSimulation(
            scene, selectedRadianceMethod, rayTracer, toneMapOptions, renderOptions, commandLine.getBatchOptions(),
            epsilon);
    }

    private static void freeMemory(MgfRpkSceneBuilder mgfSceneBuilder) {
        mgfSceneBuilder.freeModel();
        PatchClusterOctreeNode.deleteCachedGeometries();
    }

    /**
    Runs the program for the given command line
    */
    public int entryPoint(int argc, String[] argv, double epsilon) {
        // 1. Default empty scene
        mainInitApplication();

        RayMatterState rayMatterState = new RayMatterState();
        BidirectionalPathTracingState bidirectionalPathState = new BidirectionalPathTracingState();
        StochasticRayTracingState stochasticRayTracingState = new StochasticRayTracingState();
        StochasticRelaxation stochasticRelaxationState = new StochasticRelaxation();
        ElementHierarchyState elementHierarchyState = new ElementHierarchyState();
        StochasticRadiosityBasisState stochasticRadiosityBasisState = new StochasticRadiosityBasisState();
        PhotonMapState photonMapState = new PhotonMapState();
        PhotonMapConfig photonMapConfig = new PhotonMapConfig();
        LightList[] lightList = new LightList[] {null};
        StochasticRelaxation.setActiveState(stochasticRelaxationState);
        ElementHierarchyState.setActiveState(elementHierarchyState);
        StochasticRadiosityBasisState.setActiveState(stochasticRadiosityBasisState);

        // 2. Set model elements from command line options
        int[] exitCode = new int[] {0};
        if ( commandLine.parse(argc, argv, epsilon, exitCode) ) {
            return exitCode[0];
        }
        applyOptions(
            epsilon,
            stochasticRelaxationState,
            elementHierarchyState,
            stochasticRadiosityBasisState,
            photonMapState,
            photonMapConfig,
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState);
        final GeneralOptions general = commandLine.getGeneralOptions();
        final String renderToneMapName = commandLine.getToneMapOptions().getToneMapName();

        // 3. Load scene elements from MGF file
        mgfConfiguration.setInitialMaterial(INITIAL_MATERIAL_NAME, INITIAL_MATERIAL_SIDED);
        mgfSceneBuilder.getMaterialConverter().setColorSpace(toneMapOptions.getColorSpace());
        selectToneMapByName(INITIAL_TONE_MAP_NAME);
        SceneBuilder.sceneBuilderCreateModel(commandLine.getSceneFile(), general.createBackground(), mgfConfiguration, mgfSceneBuilder, selectedRadianceMethod, scene, toneMapOptions, epsilon);
        selectToneMapByName(renderToneMapName);

        // 4. Run main radiosity simulation and export result
        executeRendering(
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState,
            lightList, epsilon);

        // X. Interactive visual debug GUI tool (JOGL + Swing)
        if ( general.isVisualDebuggerEnabled() ) {
            GlutDebugState debugState = new GlutDebugState();
            GlutDebugToolsModel debugToolsModel = new GlutDebugToolsModel();
            debugToolsModel.scene = scene;
            debugToolsModel.radianceMethod = selectedRadianceMethod;
            debugToolsModel.renderOptions = renderOptions;
            debugToolsModel.toneMapOptions = toneMapOptions;
            debugToolsModel.debugState = debugState;

            GlutDebugTools glutDebugTools = new GlutDebugTools(debugToolsModel);
            glutDebugTools.executeGlutGui(argv[0], commandLine.getWindowOptions());
        }

        // 5. Free used memory
        freeMemory(mgfSceneBuilder);

        if ( rayTracer != null ) {
            rayTracer.terminate();
            rayTracer = null;
        }
        if ( lightList[0] != null ) {
            lightList[0] = null;
        }

        return 0;
    }
}
