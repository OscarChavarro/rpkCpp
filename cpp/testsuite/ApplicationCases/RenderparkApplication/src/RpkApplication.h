#ifndef __RPK_APPLICATION__
#define __RPK_APPLICATION__

#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/io/mgfRpk/MgfRpkSceneBuilder.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

#ifdef RAYTRACING_ENABLED
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
    #include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
    #include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
    #include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#endif

class RpkApplication {
  private:
    static constexpr bool DEFAULT_MONOCHROME = false;
    // MGF initial material context: faces read before any material is
    // selected get no material (a null PhongMaterial)
    static constexpr const char *INITIAL_MATERIAL_NAME = "(default)";
    static constexpr bool INITIAL_MATERIAL_SIDED = false;
    int imageOutputWidth;
    int imageOutputHeight;
    Scene *scene;
    ParseRuntimeContext *mgfContext;
    MgfRpkSceneBuilder *mgfSceneBuilder;
    RadianceMethod *selectedRadianceMethod;
    ToneMap *selectedToneMap;
    ToneMappingContext toneMapOptions;
    RpkConfiguration *renderOptions;
    RayTracer *rayTracer;
    bool glutDebugEnabled;

    void selectToneMapByName(const char *name);
    static bool isRaytracingDependentOption(const char *argument);
    static void failIfUnsupportedRaytracingOptionRequested(int argc, char **argv);
    static void mainInitApplication();
    void mainParseOptions(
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
            );
    void mainCreateOffscreenCanvasWindow() const;
    void executeRendering(
        const char *rayTracerName,
        double epsilon
#ifdef RAYTRACING_ENABLED
        ,
        RayMatterState &rayMatterState,
        BidirectionalPathTracingState &bidirectionalPathState,
        StochasticRayTracingState &stochasticRayTracingState,
        LightList *&lightList
#endif
        );
    static void freeMemory(ParseRuntimeContext *mgfContext, MgfRpkSceneBuilder *mgfSceneBuilder, RadianceMethod *radianceMethod);

  public:
    RpkApplication(double epsilon);
    ~RpkApplication();

    /**
    Runs the program for the given command line
    */
    int entryPoint(int argc, char *argv[], double epsilon);
};

#endif
