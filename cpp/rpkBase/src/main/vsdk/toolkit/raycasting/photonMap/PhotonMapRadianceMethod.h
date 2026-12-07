#ifndef __PHOTON_MAP_RADIANCE_METHOD__
#define __PHOTON_MAP_RADIANCE_METHOD__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/material/BsdfComponentInfo.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
#include "vsdk/toolkit/raycasting/raytracing/SurfaceSampler.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMap.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class PhotonMapRadianceMethod final : public RadianceMethod {
  private:
    static constexpr int STRING_LENGTH = 1000;
    static bool doingLocalRayCasting;

    PhotonMapState &photonMapState;
    PhotonMapConfig &photonMapConfig;

    static void appendStatsText(char *buffer, int *offset, const char *format, ...);
    void photonMapRadiosityUpdateCpuSecs();
    void photonMapChooseSurfaceSampler(SurfaceSampler **samplerPtr);
    ColorRgb
    photonMapDoComputePixelFluxEstimate(
        const CameraRaySampler *camera,
        PhotonMapConfig *config,
        const RadianceMethod *radianceMethod,
        double epsilon);
    void
    photonMapDoScreenNEE(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        PhotonMapConfig *config,
        const RadianceMethod *radianceMethod,
        double epsilon);
    bool
    photonMapDoPhotonStore(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *node,
        const ColorRgb &power,
        double epsilon);
    void
    photonMapHandlePath(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        PhotonMapConfig *config,
        const RadianceMethod *radianceMethod,
        double epsilon);
    void
    photonMapTracePath(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        Background *sceneBackground,
        PhotonMapConfig *config,
        int bsdfFlags,
        double epsilon);
    void
    photonMapTracePaths(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        Background *sceneBackground,
        PhotonMapConfig *config,
        int numberOfPaths,
        double epsilon,
        int bsdfFlags = BsdfComponentInfo::BSDF_ALL_COMPONENTS,
        const RadianceMethod *radianceMethod = nullptr);
    void
    photonMapBRRealIteration(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        Background *sceneBackground,
        const RadianceMethod *radianceMethod,
        double epsilon);

  public:
    explicit PhotonMapRadianceMethod(PhotonMapState &photonMapState, PhotonMapConfig &photonMapConfig);
    ~PhotonMapRadianceMethod() final;
    const char *getRadianceMethodName() const final;
    void parseOptions(int *argc, char **argv) final;
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions) final;
    bool doStep(Scene *scene, RendererConfiguration *renderOptions, double epsilon) final;
    void terminate(java::ArrayList<Patch *> *scenePatches) final;
    ColorRgb getRadiance(const CameraRaySampler *camera, const Patch *patch, double u, double v, Vector3Dd dir, const RendererConfiguration *renderOptions, double epsilon) const final;
    Element *createPatchData(Patch *patch) final;
    void destroyPatchData(Patch *patch) final;
    char *getStats() const final;

    ColorRgb getNodeGRadiance(SimpleRaytracingPathNode *node, double epsilon) const;
    ColorRgb getNodeCRadiance(SimpleRaytracingPathNode *node, double epsilon) const;
};

#endif
