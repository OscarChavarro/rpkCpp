#ifndef __RPK_VULKAN_STOCHASTIC_RAYTRACER__
#define __RPK_VULKAN_STOCHASTIC_RAYTRACER__

#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

/**
The stochastic raytracer (StochasticRaytracer) on the GPU, computed by
etc/vulkanShaders/renderPark/stochasticRaytracing.comp: each pixel as the
parallel final image of the CPU computes it, with the sequence of the pixel
(SplitMix64Sequence). The CPU takes that path for a random walk solution
with more than one thread; otherwise it draws from the global drand48
stream, and the images agree in distribution only. The image goes through a
ScreenBuffer, as the one of the CPU.
*/
class RpkVulkanStochasticRaytracer final : public RayTracer {
  private:
    static constexpr char NAME[] = "Stochastic Raytracing (Vulkan)";

    RpkVulkanDevice *device;
    StochasticRayTracingState &state;
    // The image of the last execute, or null: RayTracer::execute is const
    mutable ScreenBuffer *lastImage;
    mutable bool failed;

  public:
    /**
    /// BORROW: `inDevice`: an open device; outlives this ray tracer
    /// BORROW: `inState`: the options of the raytracer, read at each execute; outlives this ray tracer.
    */
    RpkVulkanStochasticRaytracer(RpkVulkanDevice *inDevice, StochasticRayTracingState &inState);
    ~RpkVulkanStochasticRaytracer() final;
    RpkVulkanStochasticRaytracer(const RpkVulkanStochasticRaytracer &) = delete;
    RpkVulkanStochasticRaytracer &operator=(const RpkVulkanStochasticRaytracer &) = delete;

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
