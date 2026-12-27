#ifndef __RPK_VULKAN_RAY_TRACERS__
#define __RPK_VULKAN_RAY_TRACERS__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

/**
The pixel-based methods that run on the GPU (doc/vulkan.md)
*/
class RpkVulkanRayTracers final {
  public:
    /**
    Creates the method of `rayTracerName` (the names of the application's
    Raytrace module) on the device.
    @param device open; it outlives the ray tracer
    @param radianceMethod the radiance method of the image, whose solution
    ray casting evaluates
    @param stochasticRayTracingState the options of the stochastic
    raytracer, read at each image; it outlives the ray tracer
    @param bidirectionalPathTracingState the options of the bidirectional
    path tracer, likewise
    @return null, with a message, when the device does not have the method
    /// OWN (return): new object; the caller deletes it
    */
    static RayTracer *create(
        const char *rayTracerName,
        RpkVulkanDevice *device,
        const RadianceMethod *radianceMethod,
        RayMatterState &rayMatterState,
        StochasticRayTracingState &stochasticRayTracingState,
        BidirectionalPathTracingState &bidirectionalPathTracingState,
        ToneMappingContext *toneMapOptions);
};

#endif
