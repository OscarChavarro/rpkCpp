#ifndef __GPU_OPTIONS__
#define __GPU_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

/**
The stages on the GPU (doc/vulkan.md, and doc/gpuCommonOptions.md of VITRAL).
The options exist in every build; a build without the Vulkan module rejects
--gpu when it runs.
*/
class GpuOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice STAGES[];
    static const int STAGE_COUNT = 3;
    static const int RADIANCE_STAGE = 0;
    static const int RAYTRACING_STAGE = 1;
    static const int ALL_STAGES = 2;
    static const CommandLineChoice PRECISIONS[];
    static const int PRECISION_COUNT = 2;
    static const int SINGLE_PRECISION = 0;
    static const int DOUBLE_PRECISION = 1;
    static const CommandLineChoice METHODS[];
    static const int METHOD_COUNT = 2;
    static const int GPU_COMPUTE = 0;
    static const int RTX = 1;
    static const CommandLineChoice TRANSFERS[];
    static const int TRANSFER_COUNT = 3;
    static const int TRANSFER_AS_NEEDED = 0;
    static const int TRANSFER_TO_CPU = 1;
    static const int TRANSFER_TO_GPU = 2;

    FlagOption gpu;
    ChoiceOption stages;
    ChoiceOption precision;
    ChoiceOption method;
    StringOption device;
    IntegerOption memoryLimit;
    ChoiceOption solutionTransfer;

  public:
    GpuOptions();
    /** Makes the errors of the names before 2026-12-27 (--vulkan) give the new ones */
    static void addRenamedOptions(CommandLineParser &parser);
    /**
    @param hasRaytracing whether there is a raytracing method
    @param isGalerkin whether the radiance method is Galerkin, the one that
    the GPU has
    @param galerkinProblem GalerkinOptions::checkGpu
    @return what is wrong with the stages, or empty
    */
    java::String checkStages(bool hasRaytracing, bool isGalerkin, const java::String &galerkinProblem) const;
    bool isGpuEnabled() const;
    bool isRadianceOnGpu(bool isGalerkin) const;
    bool isRaytracingOnGpu(bool hasRaytracing) const;
    /**
    Whether the solution of a radiance method on the GPU stays there until
    something of the CPU asks for it, and not only until the iteration ends
    @param isConsumerOnGpu whether the raytracing method reads it there
    */
    bool isSolutionKeptOnGpu(bool isConsumerOnGpu) const;
    bool isDoublePrecision() const;
    bool isHardwareRays() const;
    /** Index or part of the name of the device, empty for the best one */
    const java::String &getDevice() const;
    /** In MB, 0 without a limit */
    int getMemoryLimit() const;
};

#endif
#endif
