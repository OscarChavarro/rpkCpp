/**
4D vector sampling
*/

#ifndef __SAMPLE_4_D__
#define __SAMPLE_4_D__

#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Faure.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Halton.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Sobol.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Sampler4DSequence.h"

/**
4D samples from the sequence chosen for stochastic relaxation and random walk
radiosity. Immutable: the stochastic relaxation state holds one, and replaces
it when the sequence changes
*/
class Sample4d final {
  private:
    static constexpr int DIMENSION = 4;
    static constexpr const char *RANDOM_NAME = "drand48";
    static constexpr const char *HALTON_NAME = "Halton";
    static constexpr const char *SCRAMBLED_HALTON_NAME = "ScramHalton";
    static constexpr const char *SOBOL_NAME = "sobol";
    static constexpr const char *ORIGINAL_FAURE_NAME = "faure";
    static constexpr const char *GENERALIZED_FAURE_NAME = "GFaure";
    static constexpr const char *NIEDERREITER_NAME = "Nied";
    static constexpr const char *UNKNOWN_NAME = "Unknown";

    Sampler4DSequence sequence;
    Halton halton;
    ScrambledHalton scrambledHalton;
    Sobol sobol;
    Faure faure;
    Niederreiter31 niederreiter;

    const char *sequenceName() const;

  public:
    explicit Sample4d(Sampler4DSequence sequence);

    Sampler4DSequence getSequence() const;
    void sample4D(unsigned index, double xi[DIMENSION]) const;
    void foldSample(double *xi1, double *xi2) const;
};

#endif
