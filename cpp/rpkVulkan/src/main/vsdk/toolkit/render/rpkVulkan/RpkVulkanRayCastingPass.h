#ifndef __RPK_VULKAN_RAY_CASTING_PASS__
#define __RPK_VULKAN_RAY_CASTING_PASS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowRecorder.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRadianceTables.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

/**
One image of ray casting on the device (etc/vulkanShaders/renderPark/
rayCasting.comp): the radiance of each pixel, over the scene that the device
holds and the tables of a radiance method given here.
*/
class RpkVulkanRayCastingPass final : private VulkanRowRecorder {
  private:
    static const char *const SHADER;
    // The push constants of rayCasting.comp, as 32 bit words
    static const int ORIGIN_X = 0;
    static const int ORIGIN_Y = 1;
    static const int SIZE_X = 2;
    static const int SIZE_Y = 3;
    static const int IMAGE_SIZE_X = 4;
    static const int IMAGE_SIZE_Y = 5;
    static const int ACCEPT_BACK = 6;
    static const int SMOOTH_SHADING = 7;
    static const int NEAR_PLANE_DISTANCE = 8; // The bits of a float
    static const int CONSTANT_COUNT = 9;
    // Numbers of each pixel: red, green, blue and PIXEL_WRITTEN (1)
    static const int PIXEL_NUMBERS = 4;

    RpkVulkanDevice &device;
    VulkanComputePipeline pipeline;
    VulkanTableBuffers shadingBuffers;
    VulkanReadbackBuffer radianceBuffer;
    java::ArrayList<VkDescriptorBufferInfo> boundBuffers;
    int32_t constants[CONSTANT_COUNT];
    java::ArrayList<double> radiances;

    void cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount) override;
    VkPipelineStageFlags2 getShaderStage() const override;
    template <class T>
    long int readRadiances(const T *valuesRef, long int pixels);

    RayTracingTime tracingTime;
  public:
    /// BORROW: `inDevice`: outlives this pass; never deleted here.
    explicit RpkVulkanRayCastingPass(RpkVulkanDevice &inDevice);
    ~RpkVulkanRayCastingPass() override;
    RpkVulkanRayCastingPass(const RpkVulkanRayCastingPass &) = delete;
    RpkVulkanRayCastingPass &operator=(const RpkVulkanRayCastingPass &) = delete;

    /**
    @param radianceTables the solution of the radiance method
    @param backfaceCulling whether the back faces are invisible
    @param smoothShading the argument of RadianceMethod::getRadiance
    @param nearPlaneDistance of the camera: what is before that plane is invisible
    @return false, with a message, when the device cannot compute the image
    */
    bool compute(
        int width, int height, const RpkVulkanRadianceTables &radianceTables, bool backfaceCulling,
        bool smoothShading, double nearPlaneDistance);

    /** Radiance of the pixel (x, y) of the last image; (0, 0) is the top left one */
    ColorRgb getRadiance(int x, int y) const;
    /** The time of the submissions of the last `compute` (no pipeline, copies or readback) */
    const RayTracingTime &getTracingTime() const;
};

#endif
