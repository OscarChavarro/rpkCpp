#include <string.h>

#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/scene/PatchClusterOctreeNode.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/processing/ClusterCreationStrategy.h"
#include "app/Batch.h"
#include "app/options/OptionsGroupCore.h"
#include "app/Radiance.h"
#include "app/RpkApplication.h"
#include "app/SceneBuilder.h"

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
    #include "app/Raytrace.h"
#endif

RpkMaterial RpkApplication::defaultMaterial("(default)", NULL, NULL, false);

RpkApplication::RpkApplication(double epsilon):
    imageOutputWidth(),
    imageOutputHeight(),
    selectedRadianceMethod(),
    selectedToneMap(NULL),
    toneMapOptions(epsilon),
    rayTracer(),
    glutDebugEnabled(false)
{
    scene = new Scene();
    mgfContext = new ParseRuntimeContext();
    mgfSceneBuilder = new MgfRpkSceneBuilder(&defaultMaterial, epsilon);
    renderOptions = new RenderOptions();
}

RpkApplication::~RpkApplication() {
    if ( selectedToneMap != NULL ) {
        delete selectedToneMap;
        selectedToneMap = NULL;
    }
    ToneMap::setActiveToneMap(NULL);
    delete scene;
    delete mgfSceneBuilder;
    delete mgfContext;
    delete renderOptions;
    if ( rayTracer != NULL ) {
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

    if ( selectedToneMap != NULL ) {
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
        StochasticRelaxation &stochasticRelaxationState,
        ElementHierarchyState &elementHierarchyState,
        StochasticRadiosityBasisState &stochasticRadiosityBasisState,
        PhotonMapState &photonMapState,
        PhotonMapConfig &photonMapConfig,
        RayMatterState &rayMatterState,
        BidirectionalPathTracingState &bidirectionalPathState,
        StochasticRayTracingState &stochasticRayTracingState, double epsilon )
{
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
        &selectedRadianceMethod,
        stochasticRelaxationState,
        elementHierarchyState,
        stochasticRadiosityBasisState,
        photonMapState,
        photonMapConfig,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState);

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
    RayMatterState &rayMatterState,
    BidirectionalPathTracingState &bidirectionalPathState,
    StochasticRayTracingState &stochasticRayTracingState,
    LightList *&lightList, double epsilon )
{
    // Create the window in which to render (canvas window)
    mainCreateOffscreenCanvasWindow();

    #ifdef RAYTRACING_ENABLED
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
        (void) rayMatterState;
        (void) bidirectionalPathState;
        (void) stochasticRayTracingState;
        (void) lightList;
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
    if ( radianceMethod != NULL ) {
        delete radianceMethod;
    }
}

int
RpkApplication::entryPoint(int argc, char *argv[], double epsilon) {
    // 1. Default empty scene
    mainInitApplication();

    RayMatterState rayMatterState;
    BidirectionalPathTracingState bidirectionalPathState;
    StochasticRayTracingState stochasticRayTracingState;
    StochasticRelaxation stochasticRelaxationState;
    ElementHierarchyState elementHierarchyState;
    StochasticRadiosityBasisState stochasticRadiosityBasisState;
    PhotonMapState photonMapState;
    PhotonMapConfig photonMapConfig;
    LightList *lightList = NULL;
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);

    // 2. Set model elements from command line options
    char rayTracerName[256];
    char initializationToneMapName[256] = "Lightness";
    char renderToneMapName[256] = "Lightness";
    mainParseOptions(
        &argc,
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
        stochasticRayTracingState, epsilon );

    // 3. Load scene elements from MGF file
    mgfContext->monochrome = DEFAULT_MONOCHROME;
    mgfContext->materialState.setInitialMaterial(String(defaultMaterial.getName()), defaultMaterial.isSided());
    mgfContext->parserConfig.setColorSpace(toneMapOptions.getColorSpace());
    selectToneMapByName(initializationToneMapName); // Note this is used for basic Galerkin model initialization
    SceneBuilder::sceneBuilderCreateModel(&argc, argv, mgfContext, mgfSceneBuilder, selectedRadianceMethod, scene, toneMapOptions, epsilon);
    selectToneMapByName(renderToneMapName);

    // 4. Run main radiosity simulation and export result
    executeRendering(
        rayTracerName,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState,
        lightList, epsilon );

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
            debugToolsModel.memoryFreeCallBack = RpkApplication::freeMemory;
            debugToolsModel.mgfContext = mgfContext;

            GlutDebugTools *glutDebugTools = new GlutDebugTools(debugToolsModel);
            glutDebugTools->executeGlutGui(argc, argv);
            delete glutDebugTools;
        }
    #endif

    // 5. Free used memory
    freeMemory(mgfContext, mgfSceneBuilder, selectedRadianceMethod);

#ifdef RAYTRACING_ENABLED
    if ( rayTracer != NULL ) {
        rayTracer->terminate();
        delete rayTracer;
        rayTracer = NULL;
    }
    if ( lightList != NULL ) {
        delete lightList;
        lightList = NULL;
    }
#endif

    return 0;
}
