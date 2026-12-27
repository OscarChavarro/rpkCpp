#include <cstring>

#include "java/lang/System.h"
#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/scene/builder/PatchClusterOctreeNode.h"
#include "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod.h"
#include "Batch.h"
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


#ifdef RAYTRACING_ENABLED
    #include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
    #include "Raytrace.h"
    #include "device/DeviceStages.h"
#endif

RpkApplication::RpkApplication(double epsilon):
    imageOutputWidth(),
    imageOutputHeight(),
    selectedRadianceMethod(),
    selectedToneMap(nullptr),
    toneMapOptions(epsilon),
    rayTracer()
#ifdef RAYTRACING_ENABLED
    ,
    deviceStages(nullptr)
#endif
{
    commandLine = new RpkCommandLine();
    scene = new Scene();
    mgfConfiguration = new MgfReaderConfiguration();
    mgfSceneBuilder = new MgfRpkSceneBuilder(epsilon);
    renderOptions = new RpkConfiguration();
}

RpkApplication::~RpkApplication() {
    if ( selectedToneMap != nullptr ) {
        delete selectedToneMap;
        selectedToneMap = nullptr;
    }
    ToneMap::setActiveToneMap(nullptr);
    delete scene;
    delete mgfSceneBuilder;
    delete mgfConfiguration;
    delete renderOptions;
    if ( rayTracer != nullptr ) {
        rayTracer->terminate();
        delete rayTracer;
    }
#ifdef RAYTRACING_ENABLED
    delete deviceStages;
#endif
    delete commandLine;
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
Sets the state of the program from the command line options, in the order
that keeps the defaults of each module: the radiance method is created
before its options are applied, as the stochastic relaxation methods set
their defaults when they are created
*/
void
RpkApplication::applyOptions(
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
    const GeneralOptions &general = commandLine->getGeneralOptions();
    mgfConfiguration->setSingleSided(general.isForceOneSided());
    mgfConfiguration->setLightQuarterCircleDivs(general.getLightQuarterCircleDivs());
    mgfConfiguration->setReflectorQuarterCircleDivs(general.getReflectorQuarterCircleDivs());
    mgfSceneBuilder->getMaterialConverter().setMonochrome(general.isMonochrome());
    scene->setAccelerationMethod(general.getSceneAcceleration());
    imageOutputWidth = general.getWidth();
    imageOutputHeight = general.getHeight();

    commandLine->getRenderOptions().applyTo(*renderOptions);
    commandLine->getToneMapOptions().applyTo(toneMapOptions, epsilon);
    commandLine->getCameraOptions().applyTo(scene->camera, imageOutputWidth, imageOutputHeight);

    selectedRadianceMethod = Radiance::createRadianceMethod(
        general.getRadianceMethod()
#ifdef RAYTRACING_ENABLED
        ,
        stochasticRelaxationState,
        elementHierarchyState,
        stochasticRadiosityBasisState,
        photonMapState,
        photonMapConfig
#endif
        );
    switch ( general.getRadianceMethod() ) {
        case GeneralOptions::DISCONTINUITY_MESHING:
            static_cast<DiscontinuityMeshingRadianceMethod *>(selectedRadianceMethod)->setConfiguration(
                commandLine->getDiscontinuityMeshingOptions().createConfiguration(general.getThreads()));
            break;
#ifdef RAYTRACING_ENABLED
        case GeneralOptions::STOCHASTIC_JACOBI:
            commandLine->getStochasticJacobiOptions().applyTo(stochasticRelaxationState, elementHierarchyState);
            break;
        case GeneralOptions::RANDOM_WALK:
            commandLine->getRandomWalkOptions().applyTo(stochasticRelaxationState);
            break;
        case GeneralOptions::PHOTON_MAP:
            commandLine->getPhotonMapOptions().applyTo(photonMapState);
            break;
#endif
        default: {
            // The solver chooses its gathering strategy from --galerkin-clustering when initialized
            GalerkinState *galerkinState = static_cast<GalerkinRadianceMethod *>(selectedRadianceMethod)->getSolver().getState();
            galerkinState->setNumberOfThreads(general.getThreads());
            commandLine->getGalerkinOptions().applyTo(*galerkinState);
            break;
        }
    }

#ifdef RAYTRACING_ENABLED
    switch ( general.getRaytracingMethod() ) {
        case GeneralOptions::RAY_MATTING:
            commandLine->getRayMattingOptions().applyTo(rayMatterState);
            break;
        case GeneralOptions::STOCHASTIC_RAYTRACING:
            commandLine->getStochasticRaytracingOptions().applyTo(stochasticRayTracingState);
            break;
        case GeneralOptions::BIDIRECTIONAL_PATH_TRACING:
            commandLine->getBidirectionalPathTracingOptions().applyTo(bidirectionalPathState);
            break;
        default:
            break;
    }
    stochasticRayTracingState.randomWalkFinalThreads = general.getThreads();
#endif
}

void
RpkApplication::mainCreateOffscreenCanvasWindow() const {
    // Set correct outputImageWidth and outputImageHeight for the camera
    scene->camera->updateViewportResize(imageOutputWidth, imageOutputHeight);
}

void
RpkApplication::executeRendering(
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
        if ( rayTracer == nullptr ) {
            rayTracer = Raytrace::rayTraceCreate(
                scene,
                &toneMapOptions,
                commandLine->getGeneralOptions().getRaytracerName(),
                rayMatterState,
                bidirectionalPathState,
                stochasticRayTracingState,
                lightList);
        } else {
            // The ray tracer of the GPU, created before the scene (--gpu)
            rayTracer->initialize(scene->lightSourcePatchList);
        }
    #endif

    Batch::batchExecuteRadianceSimulation(
        scene, selectedRadianceMethod, rayTracer, &toneMapOptions, renderOptions, commandLine->getBatchOptions(),
        epsilon);
}

void
RpkApplication::freeMemory(MgfRpkSceneBuilder *mgfSceneBuilder, RadianceMethod *radianceMethod) {
    mgfSceneBuilder->freeModel();
    PatchClusterOctreeNode::deleteCachedGeometries();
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
    int exitCode = 0;
    if ( commandLine->parse(argc, argv, epsilon, &exitCode) ) {
        return exitCode;
    }
    applyOptions(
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
    const GeneralOptions &general = commandLine->getGeneralOptions();
#ifdef RAYTRACING_ENABLED
    // The GPU first: without it the program ends before the long computations
    const GpuOptions &gpu = commandLine->getGpuOptions();
    const bool isRadianceOnGpu = gpu.isRadianceOnGpu(general.getRadianceMethod() == GeneralOptions::GALERKIN);
    bool isSolutionKeptOnGpu = false;
    if ( gpu.isGpuEnabled() ) {
        deviceStages = DeviceStages::open(
            gpu.isDoublePrecision(), gpu.isHardwareRays(), gpu.getDevice(), gpu.getMemoryLimit());
        if ( deviceStages == nullptr ) {
            return 1;
        }
        const bool hasRaytracing = general.getRaytracingMethod() != GeneralOptions::NO_RAYTRACING;
        const bool isRaytracingOnGpu = gpu.isRaytracingOnGpu(hasRaytracing);
        if ( isRaytracingOnGpu ) {
            rayTracer = deviceStages->createRayTracer(
                general.getRaytracerName(), selectedRadianceMethod, rayMatterState, stochasticRayTracingState,
                bidirectionalPathState, &toneMapOptions);
            if ( rayTracer == nullptr ) {
                return 1;
            }
        }
        // Ray casting is the raytracing method that reads the solution of the device
        isSolutionKeptOnGpu = isRadianceOnGpu
            && gpu.isSolutionKeptOnGpu(isRaytracingOnGpu && rayTracer->usesDeviceSolution());
        java::System::out.printf("--gpu: radiance method on the %s, raytracing method %s\n",
            !isRadianceOnGpu ? "CPU" : isSolutionKeptOnGpu ? "GPU (its solution stays there)" : "GPU (each iteration is copied to the CPU)",
            isRaytracingOnGpu ? "on the GPU" : hasRaytracing ? "on the CPU" : "none");
    }
#endif
    const char *renderToneMapName = commandLine->getToneMapOptions().getToneMapName();

    // 3. Load scene elements from MGF file
    mgfConfiguration->setInitialMaterial(java::String(INITIAL_MATERIAL_NAME), INITIAL_MATERIAL_SIDED);
    mgfSceneBuilder->getMaterialConverter().setColorSpace(toneMapOptions.getColorSpace());
    selectToneMapByName(INITIAL_TONE_MAP_NAME);
    SceneBuilder::sceneBuilderCreateModel(commandLine->getSceneFile().c_str(), general.createBackground(), *mgfConfiguration, mgfSceneBuilder, selectedRadianceMethod, scene, toneMapOptions, epsilon);
    selectToneMapByName(renderToneMapName);

#ifdef RAYTRACING_ENABLED
    if ( isRadianceOnGpu && !deviceStages->attachRadianceMethod(
            static_cast<GalerkinRadianceMethod *>(selectedRadianceMethod), *scene, isSolutionKeptOnGpu) ) {
        return 1;
    }
#endif

    // 4. Run main radiosity simulation and export result
    executeRendering(
        epsilon
#ifdef RAYTRACING_ENABLED
        ,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState,
        lightList
#endif
        );

#ifdef RAYTRACING_ENABLED
    if ( isRadianceOnGpu ) {
        deviceStages->printRadianceStatistics();
    }
#endif

    // X. Interactive visual debug GUI tool
    #ifdef OPEN_GL_ENABLED
        if ( general.isVisualDebuggerEnabled() ) {
            selectedRadianceMethod->readSolution(scene, "the visual debugger");
            GlutDebugState debugState;
            GlutDebugToolsModel debugToolsModel;
            debugToolsModel.scene = scene;
            debugToolsModel.radianceMethod = selectedRadianceMethod;
            debugToolsModel.renderOptions = renderOptions;
            debugToolsModel.toneMapOptions = &toneMapOptions;
            debugToolsModel.debugState = &debugState;

            GlutDebugTools *glutDebugTools = new GlutDebugTools(debugToolsModel);
            glutDebugTools->executeGlutGui(argv[0], commandLine->getWindowOptions());
            delete glutDebugTools;
        }
    #endif

    // 5. Free used memory
    freeMemory(mgfSceneBuilder, selectedRadianceMethod);
    int status = 0;

#ifdef RAYTRACING_ENABLED
    if ( rayTracer != nullptr ) {
        status = rayTracer->hasFailed() ? 1 : 0;
        rayTracer->terminate();
        delete rayTracer;
        rayTracer = nullptr;
    }
    delete deviceStages;
    deviceStages = nullptr;
    if ( lightList != nullptr ) {
        delete lightList;
        lightList = nullptr;
    }
#endif

    return status;
}
