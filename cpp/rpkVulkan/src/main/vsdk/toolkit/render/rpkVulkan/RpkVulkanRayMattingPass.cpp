#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayMattingPass.h"

const char *const RpkVulkanRayMattingPass::SHADER = "rayMatting.comp";

RpkVulkanRayMattingPass::RpkVulkanRayMattingPass(RpkVulkanDevice &inDevice):
    device(inDevice), pipeline(), hitBuffer(), boundBuffers(), hits()
{
    for ( int i = 0; i < CONSTANT_COUNT; i++ ) {
        constants[i] = 0;
    }
    hitBuffer.init(device.getSession().getAllocator());
}

RpkVulkanRayMattingPass::~RpkVulkanRayMattingPass() {
    vkDeviceWaitIdle(device.getSession().getDevice());
    pipeline.destroy();
    hitBuffer.destroy();
}

void
RpkVulkanRayMattingPass::cmdComputeRows(VkCommandBuffer cmd, const int firstRow, const int rowCount) {
    constants[ORIGIN_Y] = firstRow;
    constants[SIZE_Y] = rowCount;
    device.cmdBind(pipeline, cmd, boundBuffers);
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(
        cmd, VulkanRowSubmitter::getGroupCount(constants[SIZE_X]), VulkanRowSubmitter::getGroupCount(rowCount), 1);
}

VkPipelineStageFlags2
RpkVulkanRayMattingPass::getShaderStage() const {
    return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

bool
RpkVulkanRayMattingPass::compute(
    const int width,
    const int height,
    const int samplesPerPixel,
    const int pixelFilter,
    const unsigned short seed[3])
{
    tracingTime = RayTracingTime();
    hits.clear();
    if ( width <= 0 || height <= 0 ) {
        return true;
    }
    const java::ArrayList<uint32_t> noSpecialization;
    if ( !device.createPipeline(pipeline, SHADER, 1, sizeof(constants), noSpecialization) ) {
        return false;
    }
    const long int pixels = (long int)width * height;
    hitBuffer.resize(sizeof(uint32_t) * (VkDeviceSize)pixels);
    boundBuffers.clear();
    for ( uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++ ) {
        boundBuffers.add(device.getSceneDescriptor(i));
    }
    boundBuffers.add(hitBuffer.getDescriptor());

    constants[ORIGIN_X] = 0;
    constants[SIZE_X] = width;
    constants[IMAGE_SIZE_X] = width;
    constants[IMAGE_SIZE_Y] = height;
    constants[SAMPLES_PER_PIXEL] = samplesPerPixel;
    constants[PIXEL_FILTER] = pixelFilter;
    for ( int i = 0; i < 3; i++ ) {
        constants[SEED + i] = seed[i];
    }
    tracingTime.begin();
    VulkanRowSubmitter::computeRows(device.getSession(), *this, 0, height);
    tracingTime.end();

    const uint32_t *values = static_cast<const uint32_t *>(hitBuffer.map());
    if ( values == nullptr ) {
        Logger::reportMessage("RpkVulkanRayMattingPass", Logger::ERROR, "", "--vulkan: the image cannot be read from the device");
        return false;
    }
    long int missing = 0;
    for ( long int i = 0; i < pixels; i++ ) {
        const uint32_t value = values[i];
        missing += (value & PIXEL_WRITTEN) == 0 ? 1 : 0;
        hits.add((int)(value & ~PIXEL_WRITTEN));
    }
    hitBuffer.unmap();
    if ( missing > 0 ) {
        Logger::reportMessage("RpkVulkanRayMattingPass", Logger::ERROR, "",
            java::String::format("--vulkan: the device did not compute %ld pixels", missing));
        return false;
    }
    return true;
}

int
RpkVulkanRayMattingPass::getHits(const int x, const int y) const {
    return hits.get((long int)y * constants[IMAGE_SIZE_X] + x);
}

const RayTracingTime &
RpkVulkanRayMattingPass::getTracingTime() const {
    return tracingTime;
}
