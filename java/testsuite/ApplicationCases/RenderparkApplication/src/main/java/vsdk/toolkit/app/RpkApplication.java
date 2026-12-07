package vsdk.toolkit.app;

import vsdk.toolkit.app.options.OptionsGroupCore;
import vsdk.toolkit.common.Random;
import vsdk.toolkit.galerkin.GalerkinRadianceMethod;
import vsdk.toolkit.galerkin.processing.ClusterCreationStrategy;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.mgfRpk.MgfRpkSceneBuilder;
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
import vsdk.toolkit.scene.PatchClusterOctreeNode;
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
import vsdk.toolkit.io.mgf.MgfParserLoader;

public class RpkApplication {
    private static final boolean DEFAULT_MONOCHROME = false;
    // MGF initial material context: faces read before any material is
    // selected get no material (a null PhongMaterial)
    private static final String INITIAL_MATERIAL_NAME = "(default)";
    private static final boolean INITIAL_MATERIAL_SIDED = false;
    private int imageOutputWidth;
    private int imageOutputHeight;
    private Scene scene;
    private ParseRuntimeContext mgfContext;
    private MgfRpkSceneBuilder mgfSceneBuilder;
    private RadianceMethod selectedRadianceMethod;
    private ToneMap selectedToneMap;
    private ToneMappingContext toneMapOptions;
    private RpkConfiguration renderOptions;
    private RayTracer rayTracer;
    private boolean glutDebugEnabled;

    public RpkApplication(double epsilon) {
        imageOutputWidth = 0;
        imageOutputHeight = 0;
        selectedRadianceMethod = null;
        selectedToneMap = null;
        toneMapOptions = new ToneMappingContext(epsilon);
        rayTracer = null;
        glutDebugEnabled = false;

        scene = new Scene();
        mgfContext = new ParseRuntimeContext();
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
Processes command line arguments
*/
    private void mainParseOptions(
        int[] argc,
        String[] argv,
        String[] rayTracerName,
        String[] toneMapName,
        StochasticRelaxation stochasticRelaxationState,
        ElementHierarchyState elementHierarchyState,
        StochasticRadiosityBasisState stochasticRadiosityBasisState,
        PhotonMapState photonMapState,
        PhotonMapConfig photonMapConfig,
        RayMatterState rayMatterState,
        BidirectionalPathTracingState bidirectionalPathState,
        StochasticRayTracingState stochasticRayTracingState,
        double epsilon)
    {
        int[] widthRef = new int[] {imageOutputWidth};
        int[] heightRef = new int[] {imageOutputHeight};
        boolean[] glutDebugRef = new boolean[] {glutDebugEnabled};

        OptionsGroupCore.parse(
            argc,
            argv,
            mgfContext,
            scene,
            renderOptions,
            toneMapOptions,
            widthRef,
            heightRef,
            glutDebugRef,
            toneMapName, epsilon);
        imageOutputWidth = widthRef[0];
        imageOutputHeight = heightRef[0];
        glutDebugEnabled = glutDebugRef[0];

        RadianceMethod[] selectedMethodRef = new RadianceMethod[] {selectedRadianceMethod};
        Radiance.radianceParseOptions(
            argc,
            argv,
            selectedMethodRef,
            stochasticRelaxationState,
            elementHierarchyState,
            stochasticRadiosityBasisState,
            photonMapState,
            photonMapConfig,
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState);
        selectedRadianceMethod = selectedMethodRef[0];

        Raytrace.rayTraceParseOptions(argc, argv, rayTracerName);

        Batch.generalParseOptions(argc, argv);
    }

    private void mainCreateOffscreenCanvasWindow() {
        // Set correct outputImageWidth and outputImageHeight for the camera
        scene.camera.updateViewportResize(imageOutputWidth, imageOutputHeight);
    }

    private void executeRendering(
        String rayTracerName,
        RayMatterState rayMatterState,
        BidirectionalPathTracingState bidirectionalPathState,
        StochasticRayTracingState stochasticRayTracingState,
        LightList[] lightList,
        double epsilon)
    {
        // Create the window in which to render (canvas window)
        mainCreateOffscreenCanvasWindow();

        stochasticRayTracingState.setRandomWalkFinalThreads(GalerkinRadianceMethod.galerkinState.numberOfThreads);
        rayTracer = Raytrace.rayTraceCreate(
            scene,
            toneMapOptions,
            rayTracerName,
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState,
            lightList);

        Batch.batchExecuteRadianceSimulation(scene, selectedRadianceMethod, rayTracer, toneMapOptions, renderOptions, epsilon);
    }

    private static void freeMemory(ParseRuntimeContext mgfContext, MgfRpkSceneBuilder mgfSceneBuilder) {
        mgfSceneBuilder.freeModel();
        MgfParserLoader.mgfFreeMemory(mgfContext);
        GalerkinRadianceMethod.freeMemory();
        PatchClusterOctreeNode.deleteCachedGeometries();
        ClusterCreationStrategy.freeClusterElements();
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
        String[] rayTracerName = new String[] {"none"};
        String[] initializationToneMapName = new String[] {"Lightness"};
        String[] renderToneMapName = new String[] {"Lightness"};
        int[] argcRef = new int[] {argc};
        mainParseOptions(
            argcRef,
            argv,
            rayTracerName,
            renderToneMapName,
            stochasticRelaxationState,
            elementHierarchyState,
            stochasticRadiosityBasisState,
            photonMapState,
            photonMapConfig,
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState, epsilon);

        Random.setNativeMode(OptionsGroupCore.isNativeRandomNumberGeneratorEnabled());
        Random.startup();

        // 3. Load scene elements from MGF file
        mgfContext.monochrome = DEFAULT_MONOCHROME;
        mgfContext.parserConfig.monochrome = DEFAULT_MONOCHROME;
        mgfContext.materialState.setInitialMaterial(INITIAL_MATERIAL_NAME, INITIAL_MATERIAL_SIDED);
        mgfContext.currentMaterial = mgfContext.materialState.currentMaterial;
        mgfContext.parserConfig.setColorSpace(toneMapOptions.getColorSpace());
        selectToneMapByName(initializationToneMapName[0]); // Note this is used for basic Galerkin model initialization
        SceneBuilder.sceneBuilderCreateModel(argcRef, argv, mgfContext, mgfSceneBuilder, selectedRadianceMethod, scene, toneMapOptions, epsilon);
        selectToneMapByName(renderToneMapName[0]);

        // 4. Run main radiosity simulation and export result
        executeRendering(
            rayTracerName[0],
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState,
            lightList, epsilon);

        // X. Interactive visual debug GUI tool (JOGL + Swing)
        if ( glutDebugEnabled ) {
            GlutDebugState debugState = new GlutDebugState();
            GlutDebugToolsModel debugToolsModel = new GlutDebugToolsModel();
            debugToolsModel.scene = scene;
            debugToolsModel.radianceMethod = selectedRadianceMethod;
            debugToolsModel.renderOptions = renderOptions;
            debugToolsModel.toneMapOptions = toneMapOptions;
            debugToolsModel.debugState = debugState;

            GlutDebugTools glutDebugTools = new GlutDebugTools(debugToolsModel);
            glutDebugTools.executeGlutGui(argc, argv);
        }

        // 5. Free used memory
        freeMemory(mgfContext, mgfSceneBuilder);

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
