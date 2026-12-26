#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/logging/Logger.h"
#include "device/DeviceRaytracing.h"

RayTracer *
DeviceRaytracing::create(
    const char * /*rayTracerName*/,
    const bool /*isDoublePrecision*/,
    const bool /*isHardwareRays*/,
    const RadianceMethod * /*radianceMethod*/,
    RayMatterState & /*rayMatterState*/,
    StochasticRayTracingState & /*stochasticRayTracingState*/,
    BidirectionalPathTracingState & /*bidirectionalPathTracingState*/,
    ToneMappingContext * /*toneMapOptions*/)
{
    Logger::reportMessage("DeviceRaytracing", Logger::ERROR, "",
        "--vulkan: this build has no Vulkan module (cpp/rpkVulkan, doc/vulkan.md)");
    return nullptr;
}

#endif
