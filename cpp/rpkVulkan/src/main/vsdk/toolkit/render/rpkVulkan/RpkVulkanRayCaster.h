#ifndef __RPK_VULKAN_RAY_CASTER__
#define __RPK_VULKAN_RAY_CASTER__

#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRadianceTables.h"

/**
Ray casting (RayCaster) on the GPU: the nearest face through the center of
each pixel, its parameters and the radiance of the solution of the radiance
method there, computed by etc/vulkanShaders/renderPark/rayCasting.comp. The
image goes through a ScreenBuffer, as the one of the CPU.
*/
class RpkVulkanRayCaster final : public RayTracer {
  private:
    static constexpr char NAME[] = "Ray Casting (Vulkan)";

    RpkVulkanDevice *device;
    // The image of the last execute, or null: RayTracer::execute is const
    mutable ScreenBuffer *lastImage;
    mutable bool failed;

    RpkVulkanRadianceTables *
    createRadianceTables(const Scene &scene, const RadianceMethod *radianceMethod, bool smoothShading, double epsilon) const;

  public:
    /** Whether the device evaluates the solutions of this radiance method */
    static bool isSupported(const RadianceMethod *radianceMethod);

    /// BORROW: `inDevice`: an open device; outlives this ray tracer
    explicit RpkVulkanRayCaster(RpkVulkanDevice *inDevice);
    ~RpkVulkanRayCaster() final;
    RpkVulkanRayCaster(const RpkVulkanRayCaster &) = delete;
    RpkVulkanRayCaster &operator=(const RpkVulkanRayCaster &) = delete;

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
    bool usesDeviceSolution() const final;
};

#endif
