#ifndef __RPK_VULKAN_GALERKIN_TABLES__
#define __RPK_VULKAN_GALERKIN_TABLES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRadianceTables.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLightTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
A Galerkin solution as the shading tables of
etc/vulkanShaders/renderPark/galerkinRadiance.glsl: for each face of the face
table (in its order), its top level element, its Jacobian and its ambient
term; for each element of the regular subdivision, its sub-elements and its
radiance coefficients.
*/
class RpkVulkanGalerkinTables final : public RpkVulkanRadianceTables {
  private:
    // GALERKIN_FACE_INTEGERS, GALERKIN_FACE_NUMBERS and
    // GALERKIN_ELEMENT_INTEGERS of galerkinRadiance.glsl
    static const int FACE_INTEGERS = 3;
    static const int FACE_NUMBERS = 7;
    static const int ELEMENT_INTEGERS = 3;
    static const int REGULAR_SUB_ELEMENTS = 4;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    int numberOfElements;
    long int firstDeviceNumber;
    int deviceStride; // Of the radiance of an element of the device; 0 when the host has it
    long int deviceNumbers;

    void addElementsBelow(int record, const GalerkinElement *elementRef);

  public:
    RpkVulkanGalerkinTables();

    /**
    @param scene the scene of the face table (RpkVulkanSceneTables)
    @param solver its Galerkin solution
    @param transportRef the device that has its radiance, or null when it is in
    the elements of the solver
    */
    /// BORROW: `transportRef`: valid during the call; never deleted here
    void build(const Scene &scene, const GalerkinSolver &solver, const VulkanLightTransport *transportRef);
    long int getDeviceNumbers() const final;
    int getRadianceMethod() const final;
    const java::ArrayList<double> &getNumbers() const final;
    const java::ArrayList<int32_t> &getIntegers() const final;
    java::String describe() const final;
};

#endif
