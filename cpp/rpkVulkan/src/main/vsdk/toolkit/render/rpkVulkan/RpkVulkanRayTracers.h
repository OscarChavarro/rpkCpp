#ifndef __RPK_VULKAN_RAY_TRACERS__
#define __RPK_VULKAN_RAY_TRACERS__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"

/**
The pixel-based methods that run on the GPU (doc/vulkan.md)
*/
class RpkVulkanRayTracers final {
  public:
    /**
    Opens the device and creates the method of `rayTracerName` (the names of
    the application's Raytrace module) on it.
    @param isDoublePrecision the double precision variant of the shaders
    @param isHardwareRays the rtx variant: ray queries over the acceleration
    structure of the faces instead of the hierarchy walk of the shader
    @param radianceMethod the radiance method of the image, whose solution
    ray casting evaluates
    @param stochasticRayTracingState the options of the stochastic
    raytracer, read at each image; it outlives the ray tracer
    @param bidirectionalPathTracingState the options of the bidirectional
    path tracer, likewise
    @return null, with a message, when the device or the method is missing
    /// OWN (return): new object; the caller deletes it
    */
    static RayTracer *create(
        const char *rayTracerName,
        bool isDoublePrecision,
        bool isHardwareRays,
        const RadianceMethod *radianceMethod,
        RayMatterState &rayMatterState,
        StochasticRayTracingState &stochasticRayTracingState,
        BidirectionalPathTracingState &bidirectionalPathTracingState,
        ToneMappingContext *toneMapOptions);
};

#endif
