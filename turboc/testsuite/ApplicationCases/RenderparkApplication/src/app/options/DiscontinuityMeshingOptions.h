#ifndef __DISCONT_MESHING_OPTIONS__
#define __DISCONT_MESHING_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"

/**
The options of --radiance-method discontinuity-meshing
*/
class DiscontinuityMeshingOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice DISCONTINUITY_MODES[];
    static const int DISCONTINUITY_MODE_COUNT = 3;
    static const CommandLineChoice LOCAL_PASSES[];
    static const int LOCAL_PASS_COUNT = 4;
    static const CommandLineChoice SHADINGS[];
    static const int SHADING_COUNT = 3;

    DoubleOption linkErrorThreshold;
    DoubleOption minimumElementArea;
    ChoiceOption discontinuities;
    ChoiceOption localPass;
    ChoiceOption shading;
    IntegerOption sourceLevels;
    FileOption segmentsOutput;
    FileOption elementsOutput;
    DoubleOption memoryLimit;

  public:
    /**
    @param radianceMethod the option that selects the radiance method
    @param discontinuityMeshingValue its value for the discontinuity meshing method
    @param defaults the configuration whose values are the defaults of the options
    */
    DiscontinuityMeshingOptions(
        const ChoiceOption &radianceMethod,
        int discontinuityMeshingValue,
        const DiscontinuityMeshingConfiguration &defaults);

    /**
    The configuration of the options given
    @param numberOfThreads the threads of the solver (the cpp port passes the
    value of --threads; this port has neither threads nor --threads, and
    passes 1)
    */
    DiscontinuityMeshingConfiguration createConfiguration(int numberOfThreads) const;
};

#endif
