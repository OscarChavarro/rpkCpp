#ifndef __RANDOM_WALK_OPTIONS__
#define __RANDOM_WALK_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

/**
The options of --radiance-method random-walk
*/
class RandomWalkOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice ESTIMATORS[];
    static const int ESTIMATOR_COUNT = 2;
    static const CommandLineChoice ESTIMATOR_KINDS[];
    static const int ESTIMATOR_KIND_COUNT = 5;

    IntegerOption rayUnits;
    FlagOption continuous;
    FlagOption controlVariate;
    FlagOption indirectOnly;
    ChoiceOption samplingSequence;
    ChoiceOption approximation;
    ChoiceOption estimator;
    ChoiceOption estimatorKind;
    IntegerOption lastN;

  public:
    RandomWalkOptions(const ChoiceOption &radianceMethod, int randomWalkValue);

    /**
    Writes the options given into the state of the method, after the method
    has set its defaults
    */
    void applyTo(StochasticRelaxation &relaxation) const;
};

#endif

#endif
