#ifndef __GALERKIN_OPTIONS__
#define __GALERKIN_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

/**
The options of --radiance-method galerkin
*/
class GalerkinOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice ITERATION_METHODS[];
    static const int ITERATION_METHOD_COUNT = 4;
    static const CommandLineChoice SHAFT_CULLING_MODES[];
    static const int SHAFT_CULLING_MODE_COUNT = 3;
    static const CommandLineChoice CLUSTERING_STRATEGIES[];
    static const int CLUSTERING_STRATEGY_COUNT = 3;

    ChoiceOption iterationMethod;
    ChoiceOption shaftCulling;
    ChoiceOption clusteringStrategy;
    FlagOption hierarchical;
    FlagOption lazyLinking;
    FlagOption clustering;
    FlagOption importance;
    FlagOption ambient;
    DoubleOption linkErrorThreshold;
    DoubleOption minimumElementArea;

  public:
    /**
    @param radianceMethod the option that selects the radiance method
    @param galerkinValue its value for the Galerkin method
    */
    GalerkinOptions(const ChoiceOption &radianceMethod, int galerkinValue);

    /**
    Writes the options given into the state
    */
    void applyTo(GalerkinState &state) const;

    /**
    @return the option that the GPU does not have, such as
    "--galerkin-shaft-culling always", or empty
    */
    java::String checkGpu() const;
};

#endif
