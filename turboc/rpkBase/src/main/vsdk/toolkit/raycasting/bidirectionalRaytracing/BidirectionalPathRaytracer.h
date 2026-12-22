#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __BI_DIRECTIONAL_PATH__
#define __BI_DIRECTIONAL_PATH__


#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingConfiguration.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class BidirectionalPathRaytracer: public RayTracer{
    #define STRINGS_SIZE 300

  private:
    static char name[];
    BidirectionalPathTracingState &bidirectionalPathState;
    LightList *&lightList;

    void
    doBptAndSubsequentImages( const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, RpkBackground *sceneBackground, BidirPathTraceConfig *config) const;

    void
    doBptDensityEstimation(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        BidirPathTraceConfig *config,
        double epsilon) const;

    static bool spikeCheck(ColorRgb color);

    static void
    addWithSpikeCheck(
        BidirPathTraceConfig *config,
        const BiPath *path,
        int nx,
        int ny,
        double pix_x,
        double pix_y,
        ColorRgb f,
        double epsilon,
        bool radSample = false);

    static void
    handlePathX0(
        const CameraRaySampler *camera,
        RpkBackground *sceneBackground,
        BidirPathTraceConfig *config,
        BiPath *path,
        double epsilon);

    static ColorRgb
    computeNeFluxEstimate(
        const CameraRaySampler *camera,
        BidirPathTraceConfig *config,
        BiPath *path,
        double epsilon,
        double *pPdf = NULL,
        double *pWeight = NULL,
        ColorRgb *fRad = NULL);

    static void
    handlePathXx(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        BidirPathTraceConfig *config,
        BiPath *path,
        double epsilon);

    static void
    handlePath1X(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        BidirPathTraceConfig *config,
        BiPath *path,
        double epsilon);

    static void
    bpCombinePaths(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        BidirPathTraceConfig *config,
        double epsilon);

  public:
    static ColorRgb
    bpCalcPixel( const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, RpkBackground *sceneBackground, int nx, int ny, BidirPathTraceConfig *config);
    BidirectionalPathRaytracer( BidirectionalPathTracingState &inBidirectionalPathState, LightList *&inLightList);
    ~BidirectionalPathRaytracer();

    void defaults();
    const char *getName() const;
    void initialize(const ArrayList<Patch *> *lightPatches) const;

    void
    execute(
        ImageOutputTarget *ip,
        Scene *scene,
        RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        bool smoothShading,
        bool backfaceCulling,
        double epsilon) const;

    bool saveImage(ImageOutputTarget *imageOutputTarget) const;
    void terminate() const;
};

#endif
#endif
