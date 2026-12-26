#ifndef __RPK_VULKAN_DEVICE__
#define __RPK_VULKAN_DEVICE__

#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanFaceAccelerationStructure.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"

/**
The GPU of the pixel-based methods: a Vulkan 1.4 device without a surface (no
window is opened), the shaders of etc/vulkanShaders/renderPark in the chosen
precision and method, and the copy of the scene tables of the last image
(with `--vulkan-method rtx`, also the acceleration structure of its faces).
*/
class RpkVulkanDevice final {
  private:
    static const char *const SHADER_DIRECTORY;
    static const char *const SINGLE_PRECISION_SUFFIX;
    static const char *const DOUBLE_PRECISION_SUFFIX;
    static const char *const HARDWARE_RAYS_SUFFIX;
    // RPK_ACCELERATION_STRUCTURE_BINDING of faceRayQueries.glsl
    static const uint32_t ACCELERATION_STRUCTURE_BINDING = 15;

    VulkanSession session;
    VulkanSceneBuffers sceneBuffers;
    RpkVulkanFaceAccelerationStructure faceAccelerationStructure;
    bool doublePrecision;
    bool hardwareRays;
    bool sceneUploaded;

  public:
    RpkVulkanDevice();
    ~RpkVulkanDevice();
    RpkVulkanDevice(const RpkVulkanDevice &) = delete;
    RpkVulkanDevice &operator=(const RpkVulkanDevice &) = delete;

    /**
    @param isDoublePrecision use the DOUBLE_PRECISION variant of the shaders
    @param isHardwareRays use the HARDWARE_RAYS variant of the shaders, whose
    rays are ray queries over the acceleration structure of the faces
    @return false, with a message, when there is no usable device
    */
    bool open(bool isDoublePrecision, bool isHardwareRays);
    bool isOpen() const;
    bool isDoublePrecision() const;
    bool isHardwareRays() const;
    VulkanSession &getSession();

    /**
    Copies the tables to the device (and builds the acceleration structure of
    the faces with hardware rays) and waits for the copy
    */
    void uploadScene(const RpkVulkanSceneTables &tables);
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
