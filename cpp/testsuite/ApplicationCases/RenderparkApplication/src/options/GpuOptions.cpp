#ifdef RAYTRACING_ENABLED

#include "options/GpuOptions.h"

const CommandLineChoice GpuOptions::STAGES[] = {
    {"radiance", GpuOptions::RADIANCE_STAGE, "The radiance method: galerkin with Jacobi iterations"},
    {"raytracing", GpuOptions::RAYTRACING_STAGE, "The raytracing method"},
    {"all", GpuOptions::ALL_STAGES, "Every stage that has a GPU version"}
};

const CommandLineChoice GpuOptions::PRECISIONS[] = {
    {"single", GpuOptions::SINGLE_PRECISION, "Shaders in single precision"},
    {"double", GpuOptions::DOUBLE_PRECISION, "Shaders in double precision, as the CPU computes"}
};

const CommandLineChoice GpuOptions::METHODS[] = {
    {"gpu-compute", GpuOptions::GPU_COMPUTE, "Compute shaders over a software hierarchy"},
    {"rtx", GpuOptions::RTX, "Hardware ray tracing: ray queries over an acceleration structure"}
};

const CommandLineChoice GpuOptions::TRANSFERS[] = {
    {"auto", GpuOptions::TRANSFER_AS_NEEDED, "gpu for ray-casting on the GPU, cpu for the others"},
    {"cpu", GpuOptions::TRANSFER_TO_CPU, "Each iteration copies it to the CPU"},
    {"gpu", GpuOptions::TRANSFER_TO_GPU, "It stays on the GPU; what needs it on the CPU copies it once"}
};

GpuOptions::GpuOptions():
    CommandLineOptionGroup("gpu", "Computation on the GPU"),
    gpu("gpu", "Run the stages of --gpu-stages on a Vulkan 1.4 GPU, without a window.", false, false),
    stages("gpu-stages", "STAGES", "What --gpu runs on the GPU.", STAGES, STAGE_COUNT, ALL_STAGES),
    precision("gpu-precision", "PRECISION", "Number type of the shaders of --gpu.", PRECISIONS,
        PRECISION_COUNT, SINGLE_PRECISION),
    method("gpu-method", "METHOD", "How the shaders of --gpu find the faces that a ray hits.", METHODS,
        METHOD_COUNT, GPU_COMPUTE),
    device("gpu-device", "DEVICE", "Device of --gpu: its index in the list of the Vulkan loader, or a part of its "
        "name. Without it, the best one.", nullptr),
    memoryLimit("gpu-memory-limit", "MB", "Refuse the scenes whose tables need more device memory than this "
        "(0: what the device has free).", 0),
    solutionTransfer("gpu-solution-transfer", "PLACE", "Where the solution of a radiance method on the GPU stays.",
        TRANSFERS, TRANSFER_COUNT, TRANSFER_AS_NEEDED)
{
    memoryLimit.setMinimum(0);
    addOption(gpu);
    addOption(stages);
    addOption(precision);
    addOption(method);
    addOption(device);
    addOption(memoryLimit);
    addOption(solutionTransfer);
}

void
GpuOptions::addRenamedOptions(CommandLineParser &parser) {
    parser.addRenamedOption("--vulkan", "--gpu");
    parser.addRenamedOption("--vulkan-precision", "--gpu-precision");
    parser.addRenamedOption("--vulkan-method", "--gpu-method");
}

java::String
GpuOptions::checkStages(
    const bool hasRaytracing,
    const bool isGalerkin,
    const java::String &galerkinProblem) const
{
    if ( !isGpuEnabled() ) {
        return java::String();
    }
    if ( stages.getValue() == RADIANCE_STAGE && !isGalerkin ) {
        return "--gpu-stages radiance: only --radiance-method galerkin runs on the GPU";
    }
    if ( isRadianceOnGpu(isGalerkin) && !galerkinProblem.isEmpty() ) {
        return "--gpu: the radiance method on the GPU does not have " + galerkinProblem
            + "; --gpu-stages raytracing leaves it on the CPU";
    }
    if ( !isRadianceOnGpu(isGalerkin) && !hasRaytracing ) {
        return "--gpu: nothing to run on the GPU without a --raytracing-method";
    }
    if ( solutionTransfer.isGiven() && !isRadianceOnGpu(isGalerkin) ) {
        return "--gpu-solution-transfer: the radiance method is not on the GPU";
    }
    return java::String();
}

bool
GpuOptions::isGpuEnabled() const {
    return gpu.getValue();
}

bool
GpuOptions::isRadianceOnGpu(const bool isGalerkin) const {
    return isGpuEnabled() && isGalerkin && stages.getValue() != RAYTRACING_STAGE;
}

bool
GpuOptions::isRaytracingOnGpu(const bool hasRaytracing) const {
    return isGpuEnabled() && hasRaytracing && stages.getValue() != RADIANCE_STAGE;
}

bool
GpuOptions::isSolutionKeptOnGpu(const bool isConsumerOnGpu) const {
    return solutionTransfer.getValue() == TRANSFER_AS_NEEDED
        ? isConsumerOnGpu : solutionTransfer.getValue() == TRANSFER_TO_GPU;
}

bool
GpuOptions::isDoublePrecision() const {
    return precision.getValue() == DOUBLE_PRECISION;
}

bool
GpuOptions::isHardwareRays() const {
    return method.getValue() == RTX;
}

const java::String &
GpuOptions::getDevice() const {
    return device.getValue();
}

int
GpuOptions::getMemoryLimit() const {
    return memoryLimit.getValue();
}

#endif
