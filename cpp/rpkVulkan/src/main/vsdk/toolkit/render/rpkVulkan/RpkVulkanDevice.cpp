#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"

// Given by the build: the directory of the SPIR-V of etc/vulkanShaders
const char *const RpkVulkanDevice::SHADER_DIRECTORY = RPK_VULKAN_SHADERS;
// Likewise, of the stages that VITRAL compiles
const char *const RpkVulkanDevice::VITRAL_SHADER_DIRECTORY = VITRAL_VULKAN_SHADERS;

static void
report(const java::String &problem) {
    Logger::reportMessage("RpkVulkanDevice", Logger::ERROR, "", java::String("--gpu: ") + problem);
}

RpkVulkanDevice::RpkVulkanDevice():
    device(), sceneBuffers(), faceAccelerationStructure(), sceneUploaded(false), lightTransportRef(nullptr)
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
RpkVulkanDevice::open(
    const bool isDoublePrecision,
    const bool isHardwareRays,
    const java::String &deviceSelector,
    const int memoryLimit)
{
    getSession().setDeviceSelector(deviceSelector);
    getSession().setMemoryLimit(static_cast<VkDeviceSize>(memoryLimit) * 1024 * 1024);
    if ( !device.open(isDoublePrecision, isHardwareRays, SHADER_DIRECTORY, "rpkCpp") ) {
        report(device.getProblem());
        return false;
    }
    if ( !getSession().getDeviceInfo().features10.shaderInt64 ) {
        report("the device has no 64 bit integers in its shaders");
        return false;
    }
    getSession().getSpirvReader().addSearchPath(VITRAL_SHADER_DIRECTORY);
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

VulkanComputeDevice &
RpkVulkanDevice::getComputeDevice() {
    return device;
}

/**
@param what the tables, for the message
*/
bool
RpkVulkanDevice::checkMemory(const char *what, const VkDeviceSize bytes) {
    if ( getSession().hasMemoryFor(bytes) ) {
        return true;
    }
    report(java::String(what) + " does not fit in the device: " + getSession().getProblem());
    return false;
}

/**
Other processes may take the memory between the check and the allocation, and
then the driver gives memory of the host, which the shaders read very slowly
*/
bool
RpkVulkanDevice::checkDowngrade() {
    const VkDeviceSize downgraded = getSession().getMemoryUsage().getDowngradedBytes();
    if ( downgraded == 0 ) {
        return true;
    }
    report(java::String("the device ran out of memory: ") + VulkanDeviceMemoryUsage::toMegabytes(downgraded) +
        " of the tables were left in the memory of the host");
    return false;
}

bool
RpkVulkanDevice::uploadScene(const RpkVulkanSceneTables &tables) {
    if ( sceneUploaded ) {
        vkDeviceWaitIdle(getSession().getDevice());
        sceneBuffers.destroy();
        faceAccelerationStructure.destroy(getSession());
        sceneUploaded = false;
    }
    VkDeviceSize required = VulkanSceneBuffers::getRequiredBytes(tables.getTables(), device.isDoublePrecision());
    if ( device.isHardwareRays() ) {
        required += VulkanPlanarFaceAccelerationStructure::getRequiredBytes(
            getSession(), tables.getFaceBounds().size() / 6);
    }
    if ( !checkMemory("the scene", required) ) {
        return false;
    }
    VkCommandBuffer cmd = getSession().getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, tables.getTables(), device.isDoublePrecision());
    getSession().submitAndWait(cmd);
    if ( device.isHardwareRays() ) {
        faceAccelerationStructure.build(getSession(), tables.getFaceBounds());
    }
    sceneUploaded = true;
    return checkDowngrade();
}

bool
RpkVulkanDevice::uploadTables(
    VulkanTableBuffers &buffers,
    const java::ArrayList<double> &numbers,
    const java::ArrayList<int32_t> &integers,
    const long int deviceNumbers)
{
    const java::ArrayList<uint32_t> noWords;
    const size_t numberBytes = device.isDoublePrecision() ? sizeof(double) : sizeof(float);
    VkDeviceSize bytes = VulkanTableBuffers::getRequiredBytes(numbers, integers, noWords, device.isDoublePrecision());
    if ( deviceNumbers > 0 ) {
        bytes += VulkanTableBuffers::getArrayBytes(numbers.size() + deviceNumbers, numberBytes);
    }
    if ( !checkMemory("the shading data", bytes) ) {
        return false;
    }
    VkCommandBuffer cmd = getSession().getCommandPool().createCommandBuffer();
    buffers.upload(cmd, numbers, integers, noWords, device.isDoublePrecision());
    if ( deviceNumbers > 0 ) {
        buffers.appendNumbers(cmd, numbers.size(), lightTransportRef->getRadianceDescriptor().buffer, deviceNumbers,
            device.isDoublePrecision());
    }
    getSession().submitAndWait(cmd);
    return checkDowngrade();
}

void
RpkVulkanDevice::setLightTransport(const VulkanLightTransport *inLightTransportRef) {
    lightTransportRef = inLightTransportRef;
}

const VulkanLightTransport *
RpkVulkanDevice::getLightTransport() const {
    return lightTransportRef;
}

void
RpkVulkanDevice::printMemoryUsage() const {
    const VulkanSession &session = device.getSession();
    java::System::out.printf("GPU memory: peak %s in tables, %s committed, of %s.\n",
        VulkanDeviceMemoryUsage::toMegabytes(session.getMemoryUsage().getPeakRequestedBytes()).c_str(),
        VulkanDeviceMemoryUsage::toMegabytes(session.getMemoryUsage().getPeakCommittedBytes()).c_str(),
        VulkanDeviceMemoryUsage::toMegabytes(session.getMemoryCapacity()).c_str());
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
