#ifndef __VULKAN_OPTIONS__
#define __VULKAN_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"

/**
The pixel-based methods on the GPU (doc/vulkan.md). The options exist
in every build; a build without the Vulkan module rejects --vulkan when it
runs.
*/
class VulkanOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice PRECISIONS[];
    static const int PRECISION_COUNT = 2;
    static const int SINGLE_PRECISION = 0;
    static const int DOUBLE_PRECISION = 1;
    static const CommandLineChoice METHODS[];
    static const int METHOD_COUNT = 2;
    static const int GPU_COMPUTE = 0;
    static const int RTX = 1;

    FlagOption vulkan;
    ChoiceOption precision;
    ChoiceOption method;

  public:
    VulkanOptions();
    bool isVulkanEnabled() const;
    bool isDoublePrecision() const;
    bool isHardwareRays() const;
};

#endif
#endif
