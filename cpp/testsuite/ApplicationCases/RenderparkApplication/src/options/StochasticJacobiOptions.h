#ifndef __STOCHASTIC_JACOBI_OPTIONS__
#define __STOCHASTIC_JACOBI_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

/**
The options of --radiance-method stochastic-jacobi
*/
class StochasticJacobiOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice SEQUENCES[];
    static const CommandLineChoice APPROXIMATIONS[];
    static const CommandLineChoice CLUSTERING_MODES[];
    static const CommandLineChoice DISPLAYS[];

    IntegerOption rayUnits;
    FlagOption bidirectional;
    FlagOption controlVariate;
    FlagOption indirectOnly;
    FlagOption importanceDriven;
    ChoiceOption samplingSequence;
    ChoiceOption approximation;
    FlagOption hierarchical;
    ChoiceOption clustering;
    DoubleOption hierarchyEpsilon;
    DoubleOption minimumElementArea;
    ChoiceOption display;
    FlagOption discardIncremental;
    FlagOption incrementalUsesImportance;
    FlagOption naiveMerging;
    FlagOption nonDiffuseFirstShot;
    IntegerOption initialLightSourceSamples;

  public:
    StochasticJacobiOptions(const ChoiceOption &radianceMethod, int stochasticJacobiValue);

    /**
    Writes the options given into the states of the method, after the
    method has set its defaults
    */
    void applyTo(StochasticRelaxation &relaxation, ElementHierarchyState &hierarchy) const;

    /**
    The sampling sequences and the approximations, shared with the random
    walk options
    */
    static const CommandLineChoice *getSequences();
    static int getSequenceCount();
    static const CommandLineChoice *getApproximations();
    static int getApproximationCount();
};

#endif

#endif
