#include <cstring>
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanBidirectionalPathTracer.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayCaster.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayMatter.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayTracers.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticRaytracer.h"

RayTracer *
RpkVulkanRayTracers::create(
    const char *rayTracerName,
    const bool isDoublePrecision,
    const bool isHardwareRays,
    const RadianceMethod *radianceMethod,
    RayMatterState &rayMatterState,
    StochasticRayTracingState &stochasticRayTracingState,
    BidirectionalPathTracingState &bidirectionalPathTracingState,
    ToneMappingContext *toneMapOptions)
{
    const bool rayMatting = strcmp(rayTracerName, "RayMatting") == 0;
    const bool rayCasting = strcmp(rayTracerName, "RayCasting") == 0;
    const bool stochasticRaytracing = strcmp(rayTracerName, "StochasticRaytracing") == 0;
    const bool bidirectionalPathTracing = strcmp(rayTracerName, "BidirectionalPathTracing") == 0;
    if ( !rayMatting && !rayCasting && !stochasticRaytracing && !bidirectionalPathTracing ) {
        Logger::reportMessage("RpkVulkanRayTracers", Logger::ERROR, "",
            java::String::format("--vulkan: the raytracing method %s does not run on the device yet", rayTracerName));
        return nullptr;
    }
    if ( rayCasting && !RpkVulkanRayCaster::isSupported(radianceMethod) ) {
        Logger::reportMessage("RpkVulkanRayTracers", Logger::ERROR, "",
            java::String::format("--vulkan: ray casting on the device does not have the radiance method %s",
                radianceMethod != nullptr ? radianceMethod->getRadianceMethodName() : "none"));
        return nullptr;
    }
    RpkVulkanDevice *device = new RpkVulkanDevice();
    if ( !device->open(isDoublePrecision, isHardwareRays) ) {
        delete device;
        return nullptr;
    }
    if ( rayCasting ) {
        return new RpkVulkanRayCaster(device);
    }
    if ( stochasticRaytracing ) {
        return new RpkVulkanStochasticRaytracer(device, stochasticRayTracingState);
    }
    if ( bidirectionalPathTracing ) {
        return new RpkVulkanBidirectionalPathTracer(device, bidirectionalPathTracingState);
    }
    return new RpkVulkanRayMatter(device, rayMatterState, toneMapOptions);
}
