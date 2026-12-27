#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayTracers.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanLinkEvaluator.h"
#include "device/DeviceStages.h"

DeviceStages::DeviceStages(RpkVulkanDevice *inDevice): device(inDevice), linkEvaluator(nullptr) {
}

DeviceStages::~DeviceStages() {
    delete linkEvaluator;
    delete device;
}

DeviceStages *
DeviceStages::open(
    const bool isDoublePrecision,
    const bool isHardwareRays,
    const java::String &deviceSelector,
    const int memoryLimit)
{
    RpkVulkanDevice *device = new RpkVulkanDevice();
    if ( !device->open(isDoublePrecision, isHardwareRays, deviceSelector, memoryLimit) ) {
        delete device;
        return nullptr;
    }
    return new DeviceStages(device);
}

RayTracer *
DeviceStages::createRayTracer(
    const char *rayTracerName,
    const RadianceMethod *radianceMethod,
    RayMatterState &rayMatterState,
    StochasticRayTracingState &stochasticRayTracingState,
    BidirectionalPathTracingState &bidirectionalPathTracingState,
    ToneMappingContext *toneMapOptions)
{
    return RpkVulkanRayTracers::create(
        rayTracerName, device, radianceMethod, rayMatterState, stochasticRayTracingState,
        bidirectionalPathTracingState, toneMapOptions);
}

bool
DeviceStages::attachRadianceMethod(
    GalerkinRadianceMethod *radianceMethod,
    const Scene &scene,
    const bool keepsSolution)
{
    linkEvaluator = new RpkVulkanLinkEvaluator(*device);
    if ( !linkEvaluator->create(scene) ) {
        return false;
    }
    radianceMethod->getSolver().setLinkEvaluator(linkEvaluator->getEvaluator());
    radianceMethod->getSolver().setLightTransport(linkEvaluator->getTransport(), !keepsSolution);
    return true;
}

void
DeviceStages::printRadianceStatistics() const {
    if ( linkEvaluator != nullptr ) {
        linkEvaluator->printStatistics();
    }
}

#endif
