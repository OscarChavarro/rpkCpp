#ifndef __RPK_VULKAN_RAY_MATTING_PASS__
#define __RPK_VULKAN_RAY_MATTING_PASS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowRecorder.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

/**
One image of ray matting on the device (etc/vulkanShaders/renderPark/
rayMatting.comp): the number of hits of each pixel, over the scene that the
device holds.
*/
class RpkVulkanRayMattingPass final : private VulkanRowRecorder {
  private:
    static const char *const SHADER;
    // The push constants of rayMatting.comp, as 32 bit words
    static const int ORIGIN_X = 0;
    static const int ORIGIN_Y = 1;
    static const int SIZE_X = 2;
    static const int SIZE_Y = 3;
    static const int IMAGE_SIZE_X = 4;
    static const int IMAGE_SIZE_Y = 5;
    static const int SAMPLES_PER_PIXEL = 6;
    static const int PIXEL_FILTER = 7;
    static const int SEED = 8;
    static const int CONSTANT_COUNT = 11;
    // PIXEL_WRITTEN of rayMatting.comp
    static const uint32_t PIXEL_WRITTEN = 0x80000000u;

    RpkVulkanDevice &device;
    VulkanComputePipeline pipeline;
    VulkanReadbackBuffer hitBuffer;
    java::ArrayList<VkDescriptorBufferInfo> boundBuffers;
    int32_t constants[CONSTANT_COUNT];
    java::ArrayList<int> hits;

    void cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount) override;
    VkPipelineStageFlags2 getShaderStage() const override;

    RayTracingTime tracingTime;
  public:
    /// BORROW: `inDevice`: outlives this pass; never deleted here.
    explicit RpkVulkanRayMattingPass(RpkVulkanDevice &inDevice);
    ~RpkVulkanRayMattingPass() override;
    RpkVulkanRayMattingPass(const RpkVulkanRayMattingPass &) = delete;
    RpkVulkanRayMattingPass &operator=(const RpkVulkanRayMattingPass &) = delete;

    /**
    @param seed the state of erand48 before the first pixel
    @return false, with a message, when the device cannot compute the image
    */
    bool compute(int width, int height, int samplesPerPixel, int pixelFilter, const unsigned short seed[3]);

    /** Hits of the pixel (x, y) of the last image; (0, 0) is the top left one */
    int getHits(int x, int y) const;
    /** The time of the submissions of the last `compute` (no pipeline, copies or readback) */
    const RayTracingTime &getTracingTime() const;
};

#endif
