#ifndef __DEVICE_STAGES__
#define __DEVICE_STAGES__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/scene/Scene.h"

class RpkVulkanDevice;
class RpkVulkanLinkEvaluator;

/**
The stages of --gpu, on one device: those of rpkVulkan (DeviceStagesVulkan.cpp)
in a build with it, none otherwise (DeviceStagesAbsent.cpp)
*/
class DeviceStages final {
  private:
    RpkVulkanDevice *device; // Owned
    RpkVulkanLinkEvaluator *linkEvaluator; // Owned; null without the radiance stage

    explicit DeviceStages(RpkVulkanDevice *inDevice);

  public:
    /** After the ray tracer and the solve that use the device */
    ~DeviceStages();
    DeviceStages(const DeviceStages &) = delete;
    DeviceStages &operator=(const DeviceStages &) = delete;

    /**
    @param deviceSelector index or part of the name, empty for the best one
    @param memoryLimit in MB, 0 without a limit
    @return null, with a message, when there is no such device
    /// OWN (return): new object; the caller deletes it
    */
    static DeviceStages *open(
        bool isDoublePrecision, bool isHardwareRays, const java::String &deviceSelector, int memoryLimit);

    /**
    @param rayTracerName a name of Raytrace, such as "RayMatting"
    @return null, with a message, when the GPU cannot run it
    /// OWN (return): new object; the caller deletes it before this one
    */
    RayTracer *createRayTracer(
        const char *rayTracerName,
        const RadianceMethod *radianceMethod,
        RayMatterState &rayMatterState,
        StochasticRayTracingState &stochasticRayTracingState,
        BidirectionalPathTracingState &bidirectionalPathTracingState,
        ToneMappingContext *toneMapOptions);

    /**
    Gives the links and the light transport of the method to the GPU, once it
    is initialized with the scene
    @param keepsSolution whether the radiance stays on the GPU until
    RadianceMethod::readSolution; each iteration reads it otherwise
    @return false, with a message, when the GPU cannot hold the scene
    */
    bool attachRadianceMethod(GalerkinRadianceMethod *radianceMethod, const Scene &scene, bool keepsSolution);
    /** What the radiance stage did on the GPU, to the standard output */
    void printRadianceStatistics() const;
};

#endif
#endif
