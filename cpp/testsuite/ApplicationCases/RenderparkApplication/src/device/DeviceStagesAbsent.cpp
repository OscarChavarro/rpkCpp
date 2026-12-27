#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/logging/Logger.h"
#include "device/DeviceStages.h"

DeviceStages::DeviceStages(RpkVulkanDevice * /*inDevice*/): device(nullptr), linkEvaluator(nullptr) {
}

DeviceStages::~DeviceStages() {
}

DeviceStages *
DeviceStages::open(
    const bool /*isDoublePrecision*/,
    const bool /*isHardwareRays*/,
    const java::String & /*deviceSelector*/,
    const int /*memoryLimit*/)
{
    Logger::reportMessage("DeviceStages", Logger::ERROR, "",
        "--gpu: this build has no Vulkan module (cpp/rpkVulkan, doc/vulkan.md)");
    return nullptr;
}

RayTracer *
DeviceStages::createRayTracer(
    const char * /*rayTracerName*/,
    const RadianceMethod * /*radianceMethod*/,
    RayMatterState & /*rayMatterState*/,
    StochasticRayTracingState & /*stochasticRayTracingState*/,
    BidirectionalPathTracingState & /*bidirectionalPathTracingState*/,
    ToneMappingContext * /*toneMapOptions*/)
{
    return nullptr;
}

bool
DeviceStages::attachRadianceMethod(
    GalerkinRadianceMethod * /*radianceMethod*/,
    const Scene & /*scene*/,
    const bool /*keepsSolution*/)
{
    return false;
}

void
DeviceStages::printRadianceStatistics() const {
}

#endif
