#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

// Given by the build: the directory of the SPIR-V of etc/vulkanShaders
const char *const RpkVulkanDevice::SHADER_DIRECTORY = RPK_VULKAN_SHADERS;

static void
report(const java::String &problem) {
    Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "", java::String("--vulkan: ") + problem);
}

RpkVulkanDevice::RpkVulkanDevice():
    device(), sceneBuffers(), faceAccelerationStructure(), sceneUploaded(false)
{
}

RpkVulkanDevice::~RpkVulkanDevice() {
    if ( device.isOpen() ) {
        vkDeviceWaitIdle(getSession().getDevice());
        sceneBuffers.destroy();
        faceAccelerationStructure.destroy(getSession());
    }
}

bool
RpkVulkanDevice::open(const bool isDoublePrecision, const bool isHardwareRays) {
    if ( !device.open(isDoublePrecision, isHardwareRays, SHADER_DIRECTORY, "rpkCpp") ) {
        report(device.getProblem());
        return false;
    }
    if ( !getSession().getDeviceInfo().features10.shaderInt64 ) {
        report("the device has no 64 bit integers in its shaders");
        return false;
    }
    sceneBuffers.init(getSession().getAllocator());
    return true;
}

bool
RpkVulkanDevice::isOpen() const {
    return device.isOpen();
}

bool
RpkVulkanDevice::isDoublePrecision() const {
    return device.isDoublePrecision();
}

bool
RpkVulkanDevice::isHardwareRays() const {
    return device.isHardwareRays();
}

VulkanSession &
RpkVulkanDevice::getSession() {
    return device.getSession();
}

void
RpkVulkanDevice::uploadScene(const RpkVulkanSceneTables &tables) {
    if ( sceneUploaded ) {
        vkDeviceWaitIdle(getSession().getDevice());
        sceneBuffers.destroy();
    }
    VkCommandBuffer cmd = getSession().getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, tables.getTables(), device.isDoublePrecision());
    getSession().submitAndWait(cmd);
    if ( device.isHardwareRays() ) {
        faceAccelerationStructure.build(getSession(), tables.getFaceBounds());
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
    java::ArrayList<uint32_t> values;
    values.add(0xFFFFFFFFu); // GEOMETRY_TYPES
    for ( long int i = 0; i < specializationValues.size(); i++ ) {
        values.add(specializationValues.get(i));
    }
    if ( !device.createPipeline(pipeline, shaderName, VulkanSceneBuffers::BINDING_COUNT + extraBindings,
            ACCELERATION_STRUCTURE_BINDING, pushConstantSize, values) ) {
        report(device.getProblem());
        return false;
    }
    return true;
}

void
RpkVulkanDevice::cmdBind(const VulkanComputePipeline &pipeline, VkCommandBuffer cmd,
    const java::ArrayList<VkDescriptorBufferInfo> &buffers) const
{
    if ( device.isHardwareRays() ) {
        pipeline.cmdBind(cmd, buffers, faceAccelerationStructure.getHandle());
    } else {
        pipeline.cmdBind(cmd, buffers);
    }
}
