#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

// Given by the build: the directory of the SPIR-V of etc/vulkanShaders
const char *const RpkVulkanDevice::SHADER_DIRECTORY = RPK_VULKAN_SHADERS;
const char *const RpkVulkanDevice::SINGLE_PRECISION_SUFFIX = ".spv";
const char *const RpkVulkanDevice::DOUBLE_PRECISION_SUFFIX = ".double.spv";
const char *const RpkVulkanDevice::HARDWARE_RAYS_SUFFIX = ".rtx";

RpkVulkanDevice::RpkVulkanDevice():
    session(), sceneBuffers(), faceAccelerationStructure(), doublePrecision(false), hardwareRays(false),
    sceneUploaded(false)
{
}

RpkVulkanDevice::~RpkVulkanDevice() {
    if ( session.isInitialized() ) {
        vkDeviceWaitIdle(session.getDevice());
        sceneBuffers.destroy();
        faceAccelerationStructure.destroy(session);
    }
}

bool
RpkVulkanDevice::open(const bool isDoublePrecision, const bool isHardwareRays) {
    doublePrecision = isDoublePrecision;
    hardwareRays = isHardwareRays;
    if ( !session.init(hardwareRays) ) {
        Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "", "--vulkan: there is no usable Vulkan 1.4 device");
        return false;
    }
    if ( hardwareRays && !session.isRayQueryEnabled() ) {
        Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "",
            "--vulkan-method rtx: the device has no ray queries (VK_KHR_ray_query)");
        return false;
    }
    if ( doublePrecision && !session.getDeviceInfo().features10.shaderFloat64 ) {
        Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "",
            "--vulkan-precision double: the device has no double precision shaders");
        return false;
    }
    if ( !session.getDeviceInfo().features10.shaderInt64 ) {
        Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "", "--vulkan: the device has no 64 bit integers in its shaders");
        return false;
    }
    session.getSpirvReader().addSearchPath(SHADER_DIRECTORY);
    sceneBuffers.init(session.getAllocator());
    return true;
}

bool
RpkVulkanDevice::isOpen() const {
    return session.isInitialized();
}

bool
RpkVulkanDevice::isDoublePrecision() const {
    return doublePrecision;
}

bool
RpkVulkanDevice::isHardwareRays() const {
    return hardwareRays;
}

VulkanSession &
RpkVulkanDevice::getSession() {
    return session;
}

void
RpkVulkanDevice::uploadScene(const RpkVulkanSceneTables &tables) {
    if ( sceneUploaded ) {
        vkDeviceWaitIdle(session.getDevice());
        sceneBuffers.destroy();
    }
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, tables.getTables(), doublePrecision);
    session.submitAndWait(cmd);
    if ( hardwareRays ) {
        faceAccelerationStructure.build(session, tables.getFaceBounds());
    }
    sceneUploaded = true;
}

VkDescriptorBufferInfo
RpkVulkanDevice::getSceneDescriptor(const uint32_t binding) const {
    return sceneBuffers.getDescriptor(binding);
}

bool
RpkVulkanDevice::createPipeline(
    VulkanComputePipeline &pipeline,
    const char *shaderName,
    const uint32_t extraBindings,
    const uint32_t pushConstantSize,
    const java::ArrayList<uint32_t> &specializationValues)
{
    pipeline.reset();
    const uint32_t bindingCount = VulkanSceneBuffers::BINDING_COUNT + extraBindings;
    for ( uint32_t i = 0; i < bindingCount; i++ ) {
        pipeline.getBindings().addBinding(i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
    if ( hardwareRays ) {
        pipeline.getBindings().addBinding(ACCELERATION_STRUCTURE_BINDING, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
            1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
    for ( long int i = 0; i < specializationValues.size(); i++ ) {
        pipeline.addSpecializationConstant((uint32_t)(i + 1), specializationValues.get(i));
    }
    const java::String file = java::String(shaderName) + java::String(hardwareRays ? HARDWARE_RAYS_SUFFIX : "") +
        java::String(doublePrecision ? DOUBLE_PRECISION_SUFFIX : SINGLE_PRECISION_SUFFIX);
    if ( !pipeline.create(session.getDevice(), session.getPipelineCache(), session.getSpirvReader(), file,
            pushConstantSize) ) {
        Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "",
            java::String::format("--vulkan: the device does not accept %s", file.c_str()));
        return false;
    }
    return true;
}

void
RpkVulkanDevice::cmdBind(const VulkanComputePipeline &pipeline, VkCommandBuffer cmd,
    const java::ArrayList<VkDescriptorBufferInfo> &buffers) const
{
    if ( hardwareRays ) {
        pipeline.cmdBind(cmd, buffers, faceAccelerationStructure.getHandle());
    } else {
        pipeline.cmdBind(cmd, buffers);
    }
}
