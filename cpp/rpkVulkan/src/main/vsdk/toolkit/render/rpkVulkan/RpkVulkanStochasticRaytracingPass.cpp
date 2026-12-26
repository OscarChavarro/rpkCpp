#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticRaytracingPass.h"

const char *const RpkVulkanStochasticRaytracingPass::SHADER = "stochasticRaytracing.comp";

RpkVulkanStochasticRaytracingPass::RpkVulkanStochasticRaytracingPass(RpkVulkanDevice &inDevice):
    device(inDevice), pipeline(), shadingBuffers(), radianceBuffer(), boundBuffers(), radiances()
{
    for ( int i = 0; i < CONSTANT_COUNT; i++ ) {
        constants[i] = 0;
    }
    shadingBuffers.init(device.getSession().getAllocator());
    radianceBuffer.init(device.getSession().getAllocator());
}

RpkVulkanStochasticRaytracingPass::~RpkVulkanStochasticRaytracingPass() {
    vkDeviceWaitIdle(device.getSession().getDevice());
    pipeline.destroy();
    shadingBuffers.destroy();
    radianceBuffer.destroy();
}

void
RpkVulkanStochasticRaytracingPass::cmdComputeRows(VkCommandBuffer cmd, const int firstRow, const int rowCount) {
    constants[ORIGIN_Y] = firstRow;
    constants[SIZE_Y] = rowCount;
    device.cmdBind(pipeline, cmd, boundBuffers);
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(
        cmd, VulkanRowSubmitter::getGroupCount(constants[SIZE_X]), VulkanRowSubmitter::getGroupCount(rowCount), 1);
}

VkPipelineStageFlags2
RpkVulkanStochasticRaytracingPass::getShaderStage() const {
    return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

/**
@return the number of pixels that the device did not write
*/
template <class T>
long int
RpkVulkanStochasticRaytracingPass::readRadiances(const T *valuesRef, const long int pixels) {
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
RpkVulkanStochasticRaytracingPass::compute(
    const int width,
    const int height,
    const RpkVulkanStochasticRaytracingTables &raytracingTables)
{
    tracingTime = RayTracingTime();
    radiances.clear();
    if ( width <= 0 || height <= 0 ) {
        return true;
    }
    const java::ArrayList<uint32_t> noWords;
    VkCommandBuffer cmd = device.getSession().getCommandPool().createCommandBuffer();
    shadingBuffers.upload(
        cmd, raytracingTables.getNumbers(), raytracingTables.getIntegers(), noWords, device.isDoublePrecision());
    device.getSession().submitAndWait(cmd);
    const java::ArrayList<uint32_t> noSpecialization;
    if ( !device.createPipeline(
            pipeline, SHADER, VulkanTableBuffers::BINDING_COUNT + 1, sizeof(constants), noSpecialization) ) {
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
    tracingTime.begin();
    VulkanRowSubmitter::computeRows(device.getSession(), *this, 0, height);
    tracingTime.end();

    const void *valuesRef = radianceBuffer.map();
    if ( valuesRef == nullptr ) {
        Logger::reportMessage("RpkVulkanStochasticRaytracingPass", Logger::ERROR, "",
            "--vulkan: the image cannot be read from the device");
        return false;
    }
    const long int missing = device.isDoublePrecision()
        ? readRadiances(static_cast<const double *>(valuesRef), pixels)
        : readRadiances(static_cast<const float *>(valuesRef), pixels);
    radianceBuffer.unmap();
    if ( missing > 0 ) {
        Logger::reportMessage("RpkVulkanStochasticRaytracingPass", Logger::ERROR, "",
            java::String::format("--vulkan: the device did not compute %ld pixels", missing));
        return false;
    }
    return true;
}

ColorRgb
RpkVulkanStochasticRaytracingPass::getRadiance(const int x, const int y) const {
    const long int i = 3L * ((long int)y * constants[IMAGE_SIZE_X] + x);
    return ColorRgb(radiances.get(i), radiances.get(i + 1), radiances.get(i + 2));
}

const RayTracingTime &
RpkVulkanStochasticRaytracingPass::getTracingTime() const {
    return tracingTime;
}
