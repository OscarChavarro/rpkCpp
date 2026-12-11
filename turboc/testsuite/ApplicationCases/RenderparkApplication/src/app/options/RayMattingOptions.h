#ifndef __RAY_MATTING_OPTIONS__
#define __RAY_MATTING_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"

/**
The options of --raytracing-method ray-matting
*/
class RayMattingOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice PIXEL_FILTERS[];
    static const int PIXEL_FILTER_COUNT = 4;

    IntegerOption samplesPerPixel;
    ChoiceOption pixelFilter;

  public:
    RayMattingOptions(const ChoiceOption &raytracingMethod, int rayMattingValue);

    void applyTo(RayMatterState &state) const;
};

#endif

#endif
