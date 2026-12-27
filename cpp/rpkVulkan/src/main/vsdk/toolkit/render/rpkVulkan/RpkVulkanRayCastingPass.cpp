#include <cstring>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayCastingPass.h"

const char *const RpkVulkanRayCastingPass::SHADER = "rayCasting.comp";

RpkVulkanRayCastingPass::RpkVulkanRayCastingPass(RpkVulkanDevice &inDevice):
    device(inDevice), pipeline(), shadingBuffers(), radianceBuffer(), boundBuffers(), radiances()
{
    for ( int i = 0; i < CONSTANT_COUNT; i++ ) {
        constants[i] = 0;
    }
    shadingBuffers.init(device.getSession().getAllocator());
    radianceBuffer.init(device.getSession().getAllocator());
}

RpkVulkanRayCastingPass::~RpkVulkanRayCastingPass() {
    vkDeviceWaitIdle(device.getSession().getDevice());
    pipeline.destroy();
    shadingBuffers.destroy();
    radianceBuffer.destroy();
}

void
RpkVulkanRayCastingPass::cmdComputeRows(VkCommandBuffer cmd, const int firstRow, const int rowCount) {
    constants[ORIGIN_Y] = firstRow;
    constants[SIZE_Y] = rowCount;
    device.cmdBind(pipeline, cmd, boundBuffers);
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(
        cmd, VulkanRowSubmitter::getGroupCount(constants[SIZE_X]), VulkanRowSubmitter::getGroupCount(rowCount), 1);
}

VkPipelineStageFlags2
RpkVulkanRayCastingPass::getShaderStage() const {
    return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

/**
@return the number of pixels that the device did not write
*/
template <class T>
long int
RpkVulkanRayCastingPass::readRadiances(const T *valuesRef, const long int pixels) {
    long int missing = 0;
    for ( long int i = 0; i < pixels; i++ ) {
        const T *pixelRef = valuesRef + PIXEL_NUMBERS * i;
        missing += pixelRef[3] == T(1) ? 0 : 1;
        radiances.add(static_cast<double>(pixelRef[0]));
        radiances.add(static_cast<double>(pixelRef[1]));
        radiances.add(static_cast<double>(pixelRef[2]));
    }
    return missing;
}

bool
RpkVulkanRayCastingPass::compute(
    const int width,
    const int height,
    const RpkVulkanRadianceTables &radianceTables,
    const bool backfaceCulling,
    const bool smoothShading,
    const double nearPlaneDistance)
{
    tracingTime = RayTracingTime();
    radiances.clear();
    if ( width <= 0 || height <= 0 ) {
        return true;
    }
    if ( !device.uploadTables(shadingBuffers, radianceTables.getNumbers(), radianceTables.getIntegers(),
            radianceTables.getDeviceNumbers()) ) {
        return false;
    }
    // RADIANCE_METHOD of rayCasting.comp
    java::ArrayList<uint32_t> specialization;
    specialization.add((uint32_t)radianceTables.getRadianceMethod());
    if ( !device.createPipeline(
            pipeline, SHADER, VulkanTableBuffers::BINDING_COUNT + 1, sizeof(constants), specialization) ) {
        return false;
    }
    const long int pixels = (long int)width * height;
    const VkDeviceSize numberSize = device.isDoublePrecision() ? sizeof(double) : sizeof(float);
    radianceBuffer.resize(numberSize * PIXEL_NUMBERS * (VkDeviceSize)pixels);
    boundBuffers.clear();
    for ( uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++ ) {
        boundBuffers.add(device.getSceneDescriptor(i));
    }
    for ( uint32_t i = 0; i < VulkanTableBuffers::BINDING_COUNT; i++ ) {
        boundBuffers.add(shadingBuffers.getDescriptor(i));
    }
    boundBuffers.add(radianceBuffer.getDescriptor());

    constants[ORIGIN_X] = 0;
    constants[SIZE_X] = width;
    constants[IMAGE_SIZE_X] = width;
    constants[IMAGE_SIZE_Y] = height;
    constants[ACCEPT_BACK] = backfaceCulling ? 0 : 1;
    constants[SMOOTH_SHADING] = smoothShading ? 1 : 0;
    const float nearDistance = static_cast<float>(nearPlaneDistance);
    memcpy(&constants[NEAR_PLANE_DISTANCE], &nearDistance, sizeof(nearDistance));
    tracingTime.begin();
    VulkanRowSubmitter::computeRows(device.getSession(), *this, 0, height);
    tracingTime.end();

    const void *valuesRef = radianceBuffer.map();
    if ( valuesRef == nullptr ) {
        Logger::reportMessage("RpkVulkanRayCastingPass", Logger::ERROR, "", "--gpu: the image cannot be read from the device");
        return false;
    }
    const long int missing = device.isDoublePrecision()
        ? readRadiances(static_cast<const double *>(valuesRef), pixels)
        : readRadiances(static_cast<const float *>(valuesRef), pixels);
    radianceBuffer.unmap();
    if ( missing > 0 ) {
        Logger::reportMessage("RpkVulkanRayCastingPass", Logger::ERROR, "",
            java::String::format("--gpu: the device did not compute %ld pixels", missing));
        return false;
    }
    return true;
}

ColorRgb
RpkVulkanRayCastingPass::getRadiance(const int x, const int y) const {
    const long int i = 3L * ((long int)y * constants[IMAGE_SIZE_X] + x);
    return ColorRgb(radiances.get(i), radiances.get(i + 1), radiances.get(i + 2));
}

const RayTracingTime &
RpkVulkanRayCastingPass::getTracingTime() const {
    return tracingTime;
}
