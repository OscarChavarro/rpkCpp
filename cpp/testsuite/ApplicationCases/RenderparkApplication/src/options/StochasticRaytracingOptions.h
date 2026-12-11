#ifndef __STOCHASTIC_RAYTRACING_OPTIONS__
#define __STOCHASTIC_RAYTRACING_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"

/**
The options of --raytracing-method stochastic-raytracing
*/
class StochasticRaytracingOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice RADIANCE_MODES[];
    static const int RADIANCE_MODE_COUNT = 4;
    static const CommandLineChoice LIGHT_MODES[];
    static const int LIGHT_MODE_COUNT = 3;
    static const CommandLineChoice REFLECTION_SAMPLINGS[];
    static const int REFLECTION_SAMPLING_COUNT = 2;

    IntegerOption samplesPerPixel;
    FlagOption progressive;
    ChoiceOption radianceMode;
    FlagOption lightSampling;
    ChoiceOption lightMode;
    IntegerOption lightSamples;
    IntegerOption scatterSamples;
    FlagOption firstDiffuseGlossy;
    IntegerOption firstDiffuseGlossySamples;
    FlagOption separateSpecular;
    ChoiceOption reflectionSampling;
    IntegerOption minimumPathLength;
    IntegerOption maximumPathLength;
    FlagOption directBackground;
    FlagOption indirectBackground;

  public:
    StochasticRaytracingOptions(const ChoiceOption &raytracingMethod, int stochasticRaytracingValue);

    void applyTo(StochasticRayTracingState &state) const;
};

#endif

#endif
