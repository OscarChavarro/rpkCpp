#ifndef __DEVICE_RAYTRACING__
#define __DEVICE_RAYTRACING__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"

/**
The ray tracers of --vulkan: those of rpkVulkan (DeviceRaytracingVulkan.cpp)
in a build with it, none otherwise (DeviceRaytracingAbsent.cpp)
*/
class DeviceRaytracing final {
  public:
    /**
    @param rayTracerName a name of Raytrace, such as "RayMatting"
    @return null, with a message, when the GPU cannot run it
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
#endif
