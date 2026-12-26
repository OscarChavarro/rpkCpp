#ifndef __RPK_VULKAN_BIDIRECTIONAL_PATH_TRACING_TABLES__
#define __RPK_VULKAN_BIDIRECTIONAL_PATH_TRACING_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanPathTables.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
What the bidirectional path tracer (BidirectionalPathRaytracer) reads of the
scene and of its options, as the shading tables of etc/vulkanShaders/
renderPark/bidirectionalPathTracingTables.glsl: the tables of the path
tracers (RpkVulkanPathTables, the light point of each face chosen by the flux
of its light), the path depths and the sampling of the lights in the header,
then, after the materials, the camera of the eye node visibility and, for
each light of the LightList, what LightList::computeOneLightImportanceReal
reads of it.

The device runs the bidirectional path tracer without SPaRs, density
estimation, spike elimination or subsequent images, on scenes without
background, textures or transmission. `build` refuses the others.
*/
class RpkVulkanBidirectionalPathTracingTables final {
  private:
    // The header of bidirectionalPathTracingTables.glsl (PATH_* and BPT_*)
    static const int HEADER_INTEGERS = 19;
    static const int MAXIMUM_EYE_DEPTH = 14;
    static const int MAXIMUM_LIGHT_DEPTH = 15;
    static const int IMPORTANT_LIGHTS = 16;
    static const int BPT_NUMBERS = 17;
    static const int SPLATS_PER_SAMPLE = 18;
    static const int LIGHT_VERTICES = 4;
    // PATH_DEPTH_CAPACITY of bidirectionalPathTracing.comp
    static const int PATH_DEPTH_CAPACITY = 16;
    // The sequences of the pixels start at pixel ^ BASE_SEED (splitMix64.glsl)
    static const uint32_t BASE_SEED = 0x2545F491u;

    RpkVulkanPathTables tables;
    int splatsPerSample;
    java::String problem;

    bool isSupported(const Scene &scene, const BidirectionalPathRaytracerConfig &config);
    void addLight(const Patch &light);

  public:
    RpkVulkanBidirectionalPathTracingTables();

    /**
    @param scene the scene of the face table (RpkVulkanSceneTables)
    @return false, with `getProblem`, when the device does not run this
    configuration or scene
    */
    bool build(const Scene &scene, const BidirectionalPathTracingState &state);
    /**
    The light tracing contributions (paths with one eye node) of each sample
    of a pixel, that land on any pixel
    */
    int getSplatsPerSample() const;
    const java::ArrayList<double> &getNumbers() const;
    const java::ArrayList<int32_t> &getIntegers() const;
    const java::String &getProblem() const;
    java::String describe() const;
};

#endif
