#ifndef __RPK_VULKAN_BIDIRECTIONAL_PATH_TRACING_PASS__
#define __RPK_VULKAN_BIDIRECTIONAL_PATH_TRACING_PASS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowRecorder.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanBidirectionalPathTracingTables.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

/**
One image of the bidirectional path tracer on the device (etc/vulkanShaders/
renderPark/bidirectionalPathTracing.comp), over the scene that the device
holds and the tables of the raytracer given here: the radiance of the paths
of the samples of each pixel, plus the contributions of the paths with one
eye node, which land on any pixel. The device writes these as splats of a
band of rows, that the host adds in the order of the pixels and samples, so
the image does not depend on the order of the device.
*/
class RpkVulkanBidirectionalPathTracingPass final : private VulkanRowRecorder {
  private:
    static const char *const SHADER;
    // The push constants of bidirectionalPathTracing.comp, as 32 bit words
    static const int ORIGIN_X = 0;
    static const int ORIGIN_Y = 1;
    static const int SIZE_X = 2;
    static const int SIZE_Y = 3;
    static const int IMAGE_SIZE_X = 4;
    static const int IMAGE_SIZE_Y = 5;
    static const int BAND_FIRST_ROW = 6;
    static const int CONSTANT_COUNT = 7;
    // Numbers of each pixel: red, green, blue and PIXEL_WRITTEN (1)
    static const int PIXEL_NUMBERS = 4;
    // Numbers of each splat: pixel index (negative without one), red, green, blue
    static const int SPLAT_NUMBERS = 4;
    // Bytes of the splats of a band, at most (but one row)
    static const long int BAND_BYTES = 64L * 1024L * 1024L;
    // Pixels a single precision number indexes exactly: 2^24
    static const long int SINGLE_PRECISION_PIXELS = 16777216L;

    RpkVulkanDevice &device;
    VulkanComputePipeline pipeline;
    VulkanTableBuffers shadingBuffers;
    VulkanReadbackBuffer radianceBuffer;
    VulkanReadbackBuffer splatBuffer;
    java::ArrayList<VkDescriptorBufferInfo> boundBuffers;
    int32_t constants[CONSTANT_COUNT];
    java::ArrayList<double> radiances;
    java::ArrayList<double> splatRadiances;

    void cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount) override;
    VkPipelineStageFlags2 getShaderStage() const override;
    template <class T>
    long int readRadiances(const T *valuesRef, long int pixels);
    template <class T>
    void addSplats(const T *valuesRef, long int splats);

    RayTracingTime tracingTime;
  public:
    /// BORROW: `inDevice`: outlives this pass; never deleted here.
    explicit RpkVulkanBidirectionalPathTracingPass(RpkVulkanDevice &inDevice);
    ~RpkVulkanBidirectionalPathTracingPass() override;
    RpkVulkanBidirectionalPathTracingPass(const RpkVulkanBidirectionalPathTracingPass &) = delete;
    RpkVulkanBidirectionalPathTracingPass &operator=(const RpkVulkanBidirectionalPathTracingPass &) = delete;

    /**
    @param samplesPerPixel the samples of each pixel of `raytracingTables`
    @return false, with a message, when the device cannot compute the image
    */
    bool compute(
        int width, int height, int samplesPerPixel, const RpkVulkanBidirectionalPathTracingTables &raytracingTables);

    /** Radiance of the paths of the samples of the pixel (x, y) with more than one eye node */
    ColorRgb getRadiance(int x, int y) const;

    /** Radiance that the paths with one eye node of all the samples leave on the pixel (x, y) */
    ColorRgb getSplatRadiance(int x, int y) const;
    /** The time of the submissions of the last `compute` (no pipeline, copies or readback) */
    const RayTracingTime &getTracingTime() const;
};

#endif
