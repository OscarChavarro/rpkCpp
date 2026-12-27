#ifndef __RPK_APPLICATION__
#define __RPK_APPLICATION__

#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/scene/builder/MgfRpkSceneBuilder.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "options/RpkCommandLine.h"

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

#ifdef RAYTRACING_ENABLED
class DeviceStages;
#endif

class RpkApplication {
  private:
    // MGF initial material context: faces read before any material is
    // selected get no material (a null PhongMaterial)
    static constexpr const char *INITIAL_MATERIAL_NAME = "(default)";
    static constexpr bool INITIAL_MATERIAL_SIDED = false;
    // Tone map of the Galerkin model initialization, before --tone-map applies
    static constexpr const char *INITIAL_TONE_MAP_NAME = "Lightness";
    int imageOutputWidth;
    int imageOutputHeight;
    Scene *scene;
    MgfReaderConfiguration *mgfConfiguration;
    MgfRpkSceneBuilder *mgfSceneBuilder;
    RadianceMethod *selectedRadianceMethod;
    ToneMap *selectedToneMap;
    ToneMappingContext toneMapOptions;
    RpkConfiguration *renderOptions;
    RayTracer *rayTracer;
    RpkCommandLine *commandLine;
#ifdef RAYTRACING_ENABLED
    DeviceStages *deviceStages; // Owned; null without --gpu
#endif

    void selectToneMapByName(const char *name);
    static void mainInitApplication();
    void applyOptions(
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
        double epsilon
#ifdef RAYTRACING_ENABLED
        ,
        RayMatterState &rayMatterState,
        BidirectionalPathTracingState &bidirectionalPathState,
        StochasticRayTracingState &stochasticRayTracingState,
        LightList *&lightList
#endif
        );
    static void freeMemory(MgfRpkSceneBuilder *mgfSceneBuilder, RadianceMethod *radianceMethod);

  public:
    RpkApplication(double epsilon);
    ~RpkApplication();

    /**
    Runs the program for the given command line
    */
    int entryPoint(int argc, char *argv[], double epsilon);
};

#endif
