#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayTracers.h"
#include "device/DeviceRaytracing.h"

RayTracer *
DeviceRaytracing::create(
    const char *rayTracerName,
    const bool isDoublePrecision,
    const bool isHardwareRays,
    const RadianceMethod *radianceMethod,
    RayMatterState &rayMatterState,
    StochasticRayTracingState &stochasticRayTracingState,
    BidirectionalPathTracingState &bidirectionalPathTracingState,
    ToneMappingContext *toneMapOptions)
{
    return RpkVulkanRayTracers::create(
        rayTracerName, isDoublePrecision, isHardwareRays, radianceMethod, rayMatterState, stochasticRayTracingState,
        bidirectionalPathTracingState, toneMapOptions);
}

#endif
