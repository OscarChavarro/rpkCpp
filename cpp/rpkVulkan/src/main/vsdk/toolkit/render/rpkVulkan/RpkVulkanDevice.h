#ifndef __RPK_VULKAN_DEVICE__
#define __RPK_VULKAN_DEVICE__

#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLightTransport.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFaceAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"

/**
The GPU of the stages of --gpu: a Vulkan 1.4 device without a surface (no
window is opened), the shaders of etc/vulkanShaders/renderPark in the chosen
precision and method, and the copy of the scene tables of the last image
(with `--gpu-method rtx`, also the acceleration structure of its faces).
*/
class RpkVulkanDevice final {
  private:
    static const char *const SHADER_DIRECTORY;
    static const char *const VITRAL_SHADER_DIRECTORY;
    // PLANAR_FACE_STRUCTURE_BINDING of sceneTables.glsl
    static const uint32_t ACCELERATION_STRUCTURE_BINDING = 15;

    VulkanComputeDevice device;
    VulkanSceneBuffers sceneBuffers;
    VulkanPlanarFaceAccelerationStructure faceAccelerationStructure;
    bool sceneUploaded;
    /// BORROW: of the RpkVulkanLinkEvaluator that uses this device; null without it
    const VulkanLightTransport *lightTransportRef;

    bool checkMemory(const char *what, VkDeviceSize bytes);

  public:
    RpkVulkanDevice();
    ~RpkVulkanDevice();
    RpkVulkanDevice(const RpkVulkanDevice &) = delete;
    RpkVulkanDevice &operator=(const RpkVulkanDevice &) = delete;

    /**
    @param isDoublePrecision use the DOUBLE_PRECISION variant of the shaders
    @param isHardwareRays use the HARDWARE_RAYS variant of the shaders, whose
    rays are ray queries over the acceleration structure of the faces
    @param deviceSelector index or part of the name of the device, empty for
    the best one
    @param memoryLimit most MB of the device for the tables, 0 for what it has
    @return false, with a message, when there is no usable device
    */
    bool open(bool isDoublePrecision, bool isHardwareRays, const java::String &deviceSelector, int memoryLimit);
    bool isOpen() const;
    bool isDoublePrecision() const;
    bool isHardwareRays() const;
    VulkanSession &getSession();
    VulkanComputeDevice &getComputeDevice();
    /** @return false, with a message, when tables were left in the memory of the host */
    bool checkDowngrade();

    /**
    Copies the tables to the device (and builds the acceleration structure of
    the faces with hardware rays) and waits for the copy
    @return false, with a message, when they do not fit in the device; then
    nothing was created
    */
    bool uploadScene(const RpkVulkanSceneTables &tables);
    /** The Galerkin solve that is on this device, or null */
    /// BORROW: `inLightTransportRef`: kept in attribute `lightTransportRef`; until it is set to null
    void setLightTransport(const VulkanLightTransport *inLightTransportRef);
    const VulkanLightTransport *getLightTransport() const;
    /**
    Copies the shading tables of a pass and waits for the copy
    @param deviceNumbers numbers that the device has, which go after the ones
    of `numbers`: the radiance of the light transport, or none
    @return false, with a message, when they do not fit in the device
    */
    bool uploadTables(VulkanTableBuffers &buffers, const java::ArrayList<double> &numbers,
        const java::ArrayList<int32_t> &integers, long int deviceNumbers);
    /** Writes the peak of the device memory of this run to the standard output */
    void printMemoryUsage() const;
    /** The scene buffers, bindings 0 to VulkanSceneBuffers::BINDING_COUNT - 1 */
    VkDescriptorBufferInfo getSceneDescriptor(uint32_t binding) const;

    /**
    A compute pipeline of a shader of etc/vulkanShaders/renderPark, with the
    scene bindings followed by `extraBindings` storage buffers (and, with
    hardware rays, the acceleration structure at binding 15)
    @param shaderName the file of the stage, such as "rayMatting.comp"
    @param specializationValues the values of the constants with
    constant_id 1, 2, ... (0 is GEOMETRY_TYPES of VITRAL, left at its default)
    @return false, with a message, when the device does not accept it
    */
    bool createPipeline(
        VulkanComputePipeline &pipeline, const char *shaderName, uint32_t extraBindings,
        uint32_t pushConstantSize, const java::ArrayList<uint32_t> &specializationValues);
    /**
    Binds a pipeline of `createPipeline`
    @param buffers one for each storage buffer binding, in their order
    */
    void cmdBind(const VulkanComputePipeline &pipeline, VkCommandBuffer cmd,
        const java::ArrayList<VkDescriptorBufferInfo> &buffers) const;
};

#endif
