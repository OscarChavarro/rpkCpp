#ifndef __BIDIRECTIONAL_PATH_TRACING_OPTIONS__
#define __BIDIRECTIONAL_PATH_TRACING_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"

/**
The options of --raytracing-method bidirectional-path-tracing
*/
class BidirectionalPathTracingOptions : public CommandLineOptionGroup {
  private:
    IntegerOption samplesPerPixel;
    FlagOption progressive;
    IntegerOption maximumEyePathLength;
    IntegerOption maximumLightPathLength;
    IntegerOption maximumPathLength;
    IntegerOption minimumPathLength;
    FlagOption lightImportance;
    FlagOption regularExpressions;
    FlagOption emitted;
    StringOption emittedExpression;
    FlagOption direct;
    StringOption directExpression;
    FlagOption indirect;
    StringOption indirectExpression;

    static void copyExpression(char *target, const StringOption &option);

  public:
    BidirectionalPathTracingOptions(const ChoiceOption &raytracingMethod, int bidirectionalPathTracingValue);

    /**
    @return empty when the regular expressions fit the state; else the
    problem
    */
    java::String checkExpressions() const;

    void applyTo(BidirectionalPathTracingState &state) const;
};

#endif

#endif
