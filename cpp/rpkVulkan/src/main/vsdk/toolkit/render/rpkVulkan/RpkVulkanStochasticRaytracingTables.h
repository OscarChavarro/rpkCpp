#ifndef __RPK_VULKAN_STOCHASTIC_RAYTRACING_TABLES__
#define __RPK_VULKAN_STOCHASTIC_RAYTRACING_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanPathTables.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
What the stochastic raytracer (StochasticRaytracer) reads of the scene and of
its options, as the shading tables of etc/vulkanShaders/renderPark/
stochasticRaytracingTables.glsl: the sampling parameters, the lights of its
LightList, then for each face of the face table (RpkVulkanSceneTables, in its
order) its material, vertices, normals, Jacobian, area and twin, then the
Phong materials (phongScattering.glsl).

The device runs the configuration of the defaults of the options: BSDF
sampling of all the components with one scattering sample, next event
estimation over all the lights, no stored radiance, no frame coherent or
correlated sampling, and scenes without background, textures or
transmission. `build` refuses the others.
*/
class RpkVulkanStochasticRaytracingTables final {
  private:
    // The header of stochasticRaytracingTables.glsl (PATH_*)
    static const int HEADER_INTEGERS = 14;
    // PATH_DEPTH_CAPACITY of stochasticRaytracing.comp
    static const int PATH_DEPTH_CAPACITY = 16;

    RpkVulkanPathTables tables;
    java::String problem;

    bool isSupported(const Scene &scene, const StochasticRayTracingState &state);

  public:
    RpkVulkanStochasticRaytracingTables();

    /**
    @param scene the scene of the face table (RpkVulkanSceneTables)
    @return false, with `getProblem`, when the device does not run this
    configuration or scene
    */
    bool build(const Scene &scene, const StochasticRayTracingState &state);
    const java::ArrayList<double> &getNumbers() const;
    const java::ArrayList<int32_t> &getIntegers() const;
    const java::String &getProblem() const;
    java::String describe() const;
};

#endif
