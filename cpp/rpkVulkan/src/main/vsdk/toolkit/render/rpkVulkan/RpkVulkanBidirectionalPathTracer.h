#ifndef __RPK_VULKAN_BIDIRECTIONAL_PATH_TRACER__
#define __RPK_VULKAN_BIDIRECTIONAL_PATH_TRACER__

#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

/**
The bidirectional path tracer (BidirectionalPathRaytracer) on the GPU,
computed by etc/vulkanShaders/renderPark/bidirectionalPathTracing.comp, with
the sequence of each pixel (SplitMix64Sequence) where the CPU draws from the
global drand48 stream: the images agree in distribution only. The image goes
through a ScreenBuffer, as the one of the CPU: the radiance of the paths of
each pixel plus the light tracing contributions that land on it.
*/
class RpkVulkanBidirectionalPathTracer final : public RayTracer {
  private:
    static constexpr char NAME[] = "Bidirectional Path Tracing (Vulkan)";

    RpkVulkanDevice *device;
    BidirectionalPathTracingState &state;
    // The image of the last execute, or null: RayTracer::execute is const
    mutable ScreenBuffer *lastImage;
    mutable bool failed;

  public:
    /**
    /// BORROW: `inDevice`: an open device; outlives this ray tracer
    /// BORROW: `inState`: the options of the raytracer, read at each execute; outlives this ray tracer.
    */
    RpkVulkanBidirectionalPathTracer(RpkVulkanDevice *inDevice, BidirectionalPathTracingState &inState);
    ~RpkVulkanBidirectionalPathTracer() final;
    RpkVulkanBidirectionalPathTracer(const RpkVulkanBidirectionalPathTracer &) = delete;
    RpkVulkanBidirectionalPathTracer &operator=(const RpkVulkanBidirectionalPathTracer &) = delete;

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
