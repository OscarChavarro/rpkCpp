#ifdef RAYTRACING_ENABLED

#include "options/VulkanOptions.h"

const CommandLineChoice VulkanOptions::PRECISIONS[] = {
    {"single", VulkanOptions::SINGLE_PRECISION, "Shaders in single precision"},
    {"double", VulkanOptions::DOUBLE_PRECISION, "Shaders in double precision, as the CPU computes"}
};

const CommandLineChoice VulkanOptions::METHODS[] = {
    {"gpu-compute", VulkanOptions::GPU_COMPUTE, "Compute shaders over a software hierarchy"},
    {"rtx", VulkanOptions::RTX, "Hardware ray tracing: ray queries over an acceleration structure"}
};

VulkanOptions::VulkanOptions():
    CommandLineOptionGroup("vulkan", "Pixel-based methods on the GPU"),
    vulkan("vulkan", "Run the raytracing method on a Vulkan 1.4 GPU, without a window.", false, false),
    precision("vulkan-precision", "PRECISION", "Number type of the shaders of --vulkan.", PRECISIONS,
        PRECISION_COUNT, SINGLE_PRECISION),
    method("vulkan-method", "METHOD", "How the shaders of --vulkan find the faces that a ray hits.", METHODS,
        METHOD_COUNT, GPU_COMPUTE)
{
    addOption(vulkan);
    addOption(precision);
    addOption(method);
}

bool
VulkanOptions::isVulkanEnabled() const {
    return vulkan.getValue();
}

bool
VulkanOptions::isDoublePrecision() const {
    return precision.getValue() == DOUBLE_PRECISION;
}

bool
VulkanOptions::isHardwareRays() const {
    return method.getValue() == RTX;
}

#endif
