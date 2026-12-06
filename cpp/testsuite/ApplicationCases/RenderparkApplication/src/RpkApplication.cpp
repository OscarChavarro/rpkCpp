#include <cstring>

#include "java/lang/System.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/scene/PatchClusterOctreeNode.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/processing/ClusterCreationStrategy.h"
#include "Batch.h"
#include "options/OptionsGroupCore.h"
#include "Radiance.h"
#include "RpkApplication.h"
#include "SceneBuilder.h"

#ifdef RAYTRACING_ENABLED
    #include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
    #include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
#endif

#ifdef OPEN_GL_ENABLED
    #include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugTools.h"
    #include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugToolsModel.h"
    #include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#endif

#ifdef MGF_ENABLED
    #include "vsdk/toolkit/io/mgf/MgfParserLoader.h"
#endif

#ifdef RAYTRACING_ENABLED
    #include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
    #include "Raytrace.h"
#endif

RpkMaterial RpkApplication::defaultMaterial("(default)", nullptr, false, nullptr, nullptr, nullptr, 1.0, 0.0, false);

#ifndef RAYTRACING_ENABLED
bool
RpkApplication::isRaytracingDependentOption(const char *argument) {
    if ( argument == nullptr ) {
        return false;
    }

    return strcmp(argument, "-raytracing-method") == 0
           || strncmp(argument, "-rts-", 5) == 0
           || strncmp(argument, "-bidir-", 7) == 0
           || strncmp(argument, "-rm-", 4) == 0
           || strncmp(argument, "-srr-", 5) == 0
           || strncmp(argument, "-rwr-", 5) == 0
           || strncmp(argument, "-pmap-", 6) == 0;
}

void
RpkApplication::failIfUnsupportedRaytracingOptionRequested(int argc, char **argv) {
    for ( int i = 0; i < argc; i++ ) {
        if ( RpkApplication::isRaytracingDependentOption(argv[i]) ) {
            java::System::err.printf(
                "ERROR: Option '%s' requires raytracing support. Rebuild with CMake flag '-DWITH_RAYTRACING=ON'.\n",
                argv[i]);
            java::System::err.flush();
            java::System::exit(1);
        }
    }
}
#endif

RpkApplication::RpkApplication(double epsilon):
    imageOutputWidth(),
    imageOutputHeight(),
    selectedRadianceMethod(),
    selectedToneMap(nullptr),
    toneMapOptions(epsilon),
    rayTracer(),
    glutDebugEnabled(false)
{
    scene = new Scene();
    mgfContext = new ParseRuntimeContext();
    mgfSceneBuilder = new MgfRpkSceneBuilder(&defaultMaterial, epsilon);
    renderOptions = new RendererConfiguration();
}

RpkApplication::~RpkApplication() {
    if ( selectedToneMap != nullptr ) {
        delete selectedToneMap;
        selectedToneMap = nullptr;
    }
    ToneMap::setActiveToneMap(nullptr);
    delete scene;
    delete mgfSceneBuilder;
    delete mgfContext;
    delete renderOptions;
    if ( rayTracer != nullptr ) {
        rayTracer->terminate();
        delete rayTracer;
    }
}

/**
Global initializations
*/
void
RpkApplication::mainInitApplication() {
    // Default vertex compare flags: both location and normal is relevant. Two
    // vertices without normal, but at the same location, are to be considered
    // different
    RpkVertex::setCompareFlags(VERTEX_COMPARE_LOCATION | VERTEX_COMPARE_NORMAL);
}

void
RpkApplication::selectToneMapByName(const char *name) {
    ToneMap *newMap;

    if ( strcmp(name, "TumblinRushmeier") == 0 ) {
        newMap = new TumblinRushmeierToneMap();
    } else if ( strcmp(name, "Ward") == 0 ) {
        newMap = new WardToneMap();
    } else if ( strcmp(name, "RevisedTR") == 0 ) {
        newMap = new RevisedTumblinRushmeierToneMap();
    } else if ( strcmp(name, "Ferwerda") == 0 ) {
        newMap = new FerwerdaToneMap();
    } else {
        newMap = new LightnessToneMap();
    }

    if ( selectedToneMap != nullptr ) {
        delete selectedToneMap;
    }
    selectedToneMap = newMap;
    ToneMap::setActiveToneMap(selectedToneMap);
    newMap->init(toneMapOptions);
}

/**
Processes command line arguments
*/
void
RpkApplication::mainParseOptions(
        int *argc,
        char **argv,
        char *rayTracerName,
        char *toneMapName,
        double epsilon
#ifdef RAYTRACING_ENABLED
        ,
        StochasticRelaxation &stochasticRelaxationState,
        ElementHierarchyState &elementHierarchyState,
        StochasticRadiosityBasisState &stochasticRadiosityBasisState,
        PhotonMapState &photonMapState,
        PhotonMapConfig &photonMapConfig,
        RayMatterState &rayMatterState,
        BidirectionalPathTracingState &bidirectionalPathState,
        StochasticRayTracingState &stochasticRayTracingState
#endif
        )
{
#ifndef RAYTRACING_ENABLED
    RpkApplication::failIfUnsupportedRaytracingOptionRequested(*argc, argv);
    (void) rayTracerName;
#endif

    OptionsGroupCore::parse(
        argc,
        argv,
        *mgfContext,
        *scene,
        *renderOptions,
        toneMapOptions,
        imageOutputWidth,
        imageOutputHeight,
        glutDebugEnabled,
        toneMapName,
        epsilon);
    Radiance::radianceParseOptions(
        argc,
        argv,
        &selectedRadianceMethod
#ifdef RAYTRACING_ENABLED
        ,
        stochasticRelaxationState,
        elementHierarchyState,
        stochasticRadiosityBasisState,
        photonMapState,
        photonMapConfig,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState
#endif
        );

#ifdef RAYTRACING_ENABLED
    Raytrace::rayTraceParseOptions(argc, argv, rayTracerName);
#endif

    Batch::generalParseOptions(argc, argv);
}

void
RpkApplication::mainCreateOffscreenCanvasWindow() const {
    // Set correct outputImageWidth and outputImageHeight for the camera
    scene->camera->xSize = imageOutputWidth;
    scene->camera->ySize = imageOutputHeight;
}

void
RpkApplication::executeRendering(
    const char *rayTracerName,
    double epsilon
#ifdef RAYTRACING_ENABLED
    ,
    RayMatterState &rayMatterState,
    BidirectionalPathTracingState &bidirectionalPathState,
    StochasticRayTracingState &stochasticRayTracingState,
    LightList *&lightList
#endif
    )
{
    // Create the window in which to render (canvas window)
    mainCreateOffscreenCanvasWindow();

    #ifdef RAYTRACING_ENABLED
        stochasticRayTracingState.randomWalkFinalThreads = GalerkinRadianceMethod::galerkinState.numberOfThreads;
        rayTracer = Raytrace::rayTraceCreate(
            scene,
            &toneMapOptions,
            rayTracerName,
            rayMatterState,
            bidirectionalPathState,
            stochasticRayTracingState,
            lightList);
    #else
        (void) rayTracerName;
    #endif

    Batch::batchExecuteRadianceSimulation(scene, selectedRadianceMethod, rayTracer, &toneMapOptions, renderOptions, epsilon);
}

void
RpkApplication::freeMemory(ParseRuntimeContext *mgfContext, MgfRpkSceneBuilder *mgfSceneBuilder, RadianceMethod *radianceMethod) {
    mgfSceneBuilder->freeModel();
#ifdef MGF_ENABLED
    MgfParserLoader::mgfFreeMemory(mgfContext);
#endif
    GalerkinRadianceMethod::freeMemory();
    PatchClusterOctreeNode::deleteCachedGeometries();
    ClusterCreationStrategy::freeClusterElements();
    if ( radianceMethod != nullptr ) {
        delete radianceMethod;
    }
}

int
RpkApplication::entryPoint(int argc, char *argv[], double epsilon) {
    // 1. Default empty scene
    mainInitApplication();

#ifdef RAYTRACING_ENABLED
    RayMatterState rayMatterState;
    BidirectionalPathTracingState bidirectionalPathState;
    StochasticRayTracingState stochasticRayTracingState;
    StochasticRelaxation stochasticRelaxationState;
    ElementHierarchyState elementHierarchyState;
    StochasticRadiosityBasisState stochasticRadiosityBasisState;
    PhotonMapState photonMapState;
    PhotonMapConfig photonMapConfig;
    LightList *lightList = nullptr;
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
#endif

    // 2. Set model elements from command line options
    char rayTracerName[256] = "none";
    char initializationToneMapName[256] = "Lightness";
    char renderToneMapName[256] = "Lightness";
    mainParseOptions(
        &argc,
        argv,
        rayTracerName,
        renderToneMapName,
        epsilon
#ifdef RAYTRACING_ENABLED
        ,
        stochasticRelaxationState,
        elementHierarchyState,
        stochasticRadiosityBasisState,
        photonMapState,
        photonMapConfig,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState
#endif
        );

    // 3. Load scene elements from MGF file
    mgfContext->monochrome = DEFAULT_MONOCHROME;
    mgfContext->materialState.setInitialMaterial(java::String(defaultMaterial.getName()), defaultMaterial.isSided());
    mgfContext->parserConfig.setColorSpace(toneMapOptions.getColorSpace());
    selectToneMapByName(initializationToneMapName); // Note this is used for basic Galerkin model initialization
    SceneBuilder::sceneBuilderCreateModel(&argc, argv, mgfContext, mgfSceneBuilder, selectedRadianceMethod, scene, toneMapOptions, epsilon);
    selectToneMapByName(renderToneMapName);

    // 4. Run main radiosity simulation and export result
    executeRendering(
        rayTracerName,
        epsilon
#ifdef RAYTRACING_ENABLED
        ,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState,
        lightList
#endif
        );

    // X. Interactive visual debug GUI tool
    #ifdef OPEN_GL_ENABLED
        if ( glutDebugEnabled ) {
            GlutDebugState debugState;
            GlutDebugToolsModel debugToolsModel;
            debugToolsModel.scene = scene;
            debugToolsModel.radianceMethod = selectedRadianceMethod;
            debugToolsModel.renderOptions = renderOptions;
            debugToolsModel.toneMapOptions = &toneMapOptions;
            debugToolsModel.debugState = &debugState;

            GlutDebugTools *glutDebugTools = new GlutDebugTools(debugToolsModel);
            glutDebugTools->executeGlutGui(argc, argv);
            delete glutDebugTools;
        }
    #endif

    // 5. Free used memory
    freeMemory(mgfContext, mgfSceneBuilder, selectedRadianceMethod);

#ifdef RAYTRACING_ENABLED
    if ( rayTracer != nullptr ) {
        rayTracer->terminate();
        delete rayTracer;
        rayTracer = nullptr;
    }
    if ( lightList != nullptr ) {
        delete lightList;
        lightList = nullptr;
    }
#endif

    return 0;
}
