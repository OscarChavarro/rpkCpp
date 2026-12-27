#ifndef __RPK_VULKAN_RAY_MATTER__
#define __RPK_VULKAN_RAY_MATTER__

#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

/**
Ray matting (RayMatter) on the GPU: the same samples, the same rays and the
same face tests, computed by etc/vulkanShaders/renderPark/rayMatting.comp.
The image goes through a ScreenBuffer, as the one of the CPU.
*/
class RpkVulkanRayMatter final : public RayTracer {
  private:
    static constexpr char NAME[] = "Ray Matting (Vulkan)";
    // The erand48 state of RayMatter::doMatting before its first pixel
    static const unsigned short SEED[3];

    RpkVulkanDevice *device;
    RayMatterState &rayMatterState;
    ToneMappingContext *toneMapOptions;
    // The image of the last execute, or null: RayTracer::execute is const
    mutable ScreenBuffer *lastImage;
    mutable bool failed;

  public:
    /**
    /// BORROW: `inDevice`: an open device; outlives this ray tracer
    /// BORROW: `inRayMatterState`, `inToneMapOptions`: outlive this ray tracer
    */
    RpkVulkanRayMatter(RpkVulkanDevice *inDevice, RayMatterState &inRayMatterState, ToneMappingContext *inToneMapOptions);
    ~RpkVulkanRayMatter() final;
    RpkVulkanRayMatter(const RpkVulkanRayMatter &) = delete;
    RpkVulkanRayMatter &operator=(const RpkVulkanRayMatter &) = delete;

    void defaults() final;
    const char *getName() const final;
    void initialize(const java::ArrayList<Patch *> *lightPatches) const final;
    void
    execute(
        ImageOutputTarget *ip,
        Scene *scene,
        RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        bool smoothShading,
        bool backfaceCulling,
        double epsilon) const final;
    bool saveImage(ImageOutputTarget *imageOutputTarget) const final;
    void terminate() const final;
    bool hasFailed() const final;
};

#endif
