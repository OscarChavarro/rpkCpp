#ifndef __RPK_VULKAN_STOCHASTIC_TABLES__
#define __RPK_VULKAN_STOCHASTIC_TABLES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRadianceTables.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
A stochastic relaxation solution (stochastic Jacobi or random walk) as the
shading tables of etc/vulkanShaders/renderPark/stochasticRadiance.glsl: what
the active StochasticRelaxation state shows, the true reflectance of each face
of the face table (in its order), and the regular subdivision of its top level
element with the values that Mcrad::monteCarloRadiosityGetRadiance reads at a
leaf.
*/
class RpkVulkanStochasticTables final : public RpkVulkanRadianceTables {
  private:
    // The layout constants of stochasticRadiance.glsl
    static const int HEADER_INTEGERS = 3;
    static const int ELEMENT_INTEGERS = 3;
    static const int REGULAR_SUB_ELEMENTS = 4;
    static const int ELEMENT_VERTICES = 4;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    int numberOfElements;

    void addColor(const ColorRgb &color);
    void addLeafBlock(const StochasticRadiosityElement *leafRef);
    void addElementsBelow(int record, const StochasticRadiosityElement *elementRef);

  public:
    RpkVulkanStochasticTables();

    /**
    @param scene the scene of the face table (RpkVulkanSceneTables), with
    the elements of the active ElementHierarchyState
    */
    void build(const Scene &scene, double epsilon);
    int getRadianceMethod() const final;
    const java::ArrayList<double> &getNumbers() const final;
    const java::ArrayList<int32_t> &getIntegers() const final;
    java::String describe() const final;
};

#endif
