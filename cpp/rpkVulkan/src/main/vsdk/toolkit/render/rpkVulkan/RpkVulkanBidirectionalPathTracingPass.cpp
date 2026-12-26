#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanBidirectionalPathTracingPass.h"

const char *const RpkVulkanBidirectionalPathTracingPass::SHADER = "bidirectionalPathTracing.comp";

RpkVulkanBidirectionalPathTracingPass::RpkVulkanBidirectionalPathTracingPass(RpkVulkanDevice &inDevice):
    device(inDevice), pipeline(), shadingBuffers(), radianceBuffer(), splatBuffer(), boundBuffers(), radiances(),
    splatRadiances()
{
    for ( int i = 0; i < CONSTANT_COUNT; i++ ) {
        constants[i] = 0;
    }
    shadingBuffers.init(device.getSession().getAllocator());
    radianceBuffer.init(device.getSession().getAllocator());
    splatBuffer.init(device.getSession().getAllocator());
}

RpkVulkanBidirectionalPathTracingPass::~RpkVulkanBidirectionalPathTracingPass() {
    vkDeviceWaitIdle(device.getSession().getDevice());
    pipeline.destroy();
    shadingBuffers.destroy();
    radianceBuffer.destroy();
    splatBuffer.destroy();
}

void
RpkVulkanBidirectionalPathTracingPass::cmdComputeRows(VkCommandBuffer cmd, const int firstRow, const int rowCount) {
    constants[ORIGIN_Y] = firstRow;
    constants[SIZE_Y] = rowCount;
    device.cmdBind(pipeline, cmd, boundBuffers);
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(
        cmd, VulkanRowSubmitter::getGroupCount(constants[SIZE_X]), VulkanRowSubmitter::getGroupCount(rowCount), 1);
}

VkPipelineStageFlags2
RpkVulkanBidirectionalPathTracingPass::getShaderStage() const {
    return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

/**
@return the number of pixels that the device did not write
*/
template <class T>
long int
RpkVulkanBidirectionalPathTracingPass::readRadiances(const T *valuesRef, const long int pixels) {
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

/** Adds the splats of a band, in their order, to the pixels they land on */
template <class T>
void
RpkVulkanBidirectionalPathTracingPass::addSplats(const T *valuesRef, const long int splats) {
    for ( long int i = 0; i < splats; i++ ) {
        const T *splatRef = valuesRef + SPLAT_NUMBERS * i;
        if ( splatRef[0] < T(0) ) {
            continue;
        }
        const long int index = 3L * static_cast<long int>(splatRef[0]);
        splatRadiances.set(index, splatRadiances.get(index) + static_cast<double>(splatRef[1]));
        splatRadiances.set(index + 1, splatRadiances.get(index + 1) + static_cast<double>(splatRef[2]));
        splatRadiances.set(index + 2, splatRadiances.get(index + 2) + static_cast<double>(splatRef[3]));
    }
}

bool
RpkVulkanBidirectionalPathTracingPass::compute(
    const int width,
    const int height,
    const int samplesPerPixel,
    const RpkVulkanBidirectionalPathTracingTables &raytracingTables)
{
    tracingTime = RayTracingTime();
    radiances.clear();
    splatRadiances.clear();
    if ( width <= 0 || height <= 0 ) {
        return true;
    }
    const long int pixels = (long int)width * height;
    if ( !device.isDoublePrecision() && pixels > SINGLE_PRECISION_PIXELS ) {
        Logger::reportMessage("RpkVulkanBidirectionalPathTracingPass", Logger::ERROR, "",
            java::String::format("--vulkan: bidirectional path tracing in single precision has images of %ld pixels "
                "at most", SINGLE_PRECISION_PIXELS));
        return false;
    }
    const java::ArrayList<uint32_t> noWords;
    VkCommandBuffer cmd = device.getSession().getCommandPool().createCommandBuffer();
    shadingBuffers.upload(
        cmd, raytracingTables.getNumbers(), raytracingTables.getIntegers(), noWords, device.isDoublePrecision());
    device.getSession().submitAndWait(cmd);
    const java::ArrayList<uint32_t> noSpecialization;
    if ( !device.createPipeline(
            pipeline, SHADER, VulkanTableBuffers::BINDING_COUNT + 2, sizeof(constants), noSpecialization) ) {
        return false;
    }

    const VkDeviceSize numberSize = device.isDoublePrecision() ? sizeof(double) : sizeof(float);
    radianceBuffer.resize(numberSize * PIXEL_NUMBERS * (VkDeviceSize)pixels);
    // The rows of a band: their splats fit in BAND_BYTES
    const long int splatsPerRow = (long int)width * samplesPerPixel * raytracingTables.getSplatsPerSample();
    const long int rowBytes = (long int)numberSize * SPLAT_NUMBERS * splatsPerRow;
    int bandRows = height;
    if ( rowBytes > 0 && rowBytes * height > BAND_BYTES ) {
        bandRows = static_cast<int>(BAND_BYTES / rowBytes);
        if ( bandRows < 1 ) {
            bandRows = 1;
        }
    }
    const long int bandSplats = splatsPerRow * bandRows;
    splatBuffer.resize(numberSize * SPLAT_NUMBERS * (VkDeviceSize)(bandSplats > 0 ? bandSplats : 1));
    for ( long int i = 0; i < 3 * pixels; i++ ) {
        splatRadiances.add(0.0);
    }

    boundBuffers.clear();
    for ( uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++ ) {
        boundBuffers.add(device.getSceneDescriptor(i));
    }
    for ( uint32_t i = 0; i < VulkanTableBuffers::BINDING_COUNT; i++ ) {
        boundBuffers.add(shadingBuffers.getDescriptor(i));
    }
    boundBuffers.add(radianceBuffer.getDescriptor());
    boundBuffers.add(splatBuffer.getDescriptor());
    constants[ORIGIN_X] = 0;
    constants[SIZE_X] = width;
    constants[IMAGE_SIZE_X] = width;
    constants[IMAGE_SIZE_Y] = height;
    for ( int band = 0; band < height; band += bandRows ) {
        const int bandEnd = band + bandRows < height ? band + bandRows : height;
        constants[BAND_FIRST_ROW] = band;
        tracingTime.begin();
        VulkanRowSubmitter::computeRows(device.getSession(), *this, band, bandEnd);
        tracingTime.end();
        if ( splatsPerRow <= 0 ) {
            continue;
        }
        const void *splatsRef = splatBuffer.map();
        if ( splatsRef == nullptr ) {
            Logger::reportMessage("RpkVulkanBidirectionalPathTracingPass", Logger::ERROR, "",
                "--vulkan: the light tracing contributions cannot be read from the device");
            return false;
        }
        const long int splats = splatsPerRow * (bandEnd - band);
        if ( device.isDoublePrecision() ) {
            addSplats(static_cast<const double *>(splatsRef), splats);
        } else {
            addSplats(static_cast<const float *>(splatsRef), splats);
        }
        splatBuffer.unmap();
    }

    const void *valuesRef = radianceBuffer.map();
    if ( valuesRef == nullptr ) {
        Logger::reportMessage("RpkVulkanBidirectionalPathTracingPass", Logger::ERROR, "",
            "--vulkan: the image cannot be read from the device");
        return false;
    }
    const long int missing = device.isDoublePrecision()
        ? readRadiances(static_cast<const double *>(valuesRef), pixels)
        : readRadiances(static_cast<const float *>(valuesRef), pixels);
    radianceBuffer.unmap();
    if ( missing > 0 ) {
        Logger::reportMessage("RpkVulkanBidirectionalPathTracingPass", Logger::ERROR, "",
            java::String::format("--vulkan: the device did not compute %ld pixels", missing));
        return false;
    }
    return true;
}

ColorRgb
RpkVulkanBidirectionalPathTracingPass::getRadiance(const int x, const int y) const {
    const long int i = 3L * ((long int)y * constants[IMAGE_SIZE_X] + x);
    return ColorRgb(radiances.get(i), radiances.get(i + 1), radiances.get(i + 2));
}

ColorRgb
RpkVulkanBidirectionalPathTracingPass::getSplatRadiance(const int x, const int y) const {
    const long int i = 3L * ((long int)y * constants[IMAGE_SIZE_X] + x);
    return ColorRgb(splatRadiances.get(i), splatRadiances.get(i + 1), splatRadiances.get(i + 2));
}

const RayTracingTime &
RpkVulkanBidirectionalPathTracingPass::getTracingTime() const {
    return tracingTime;
}
