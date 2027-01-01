#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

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

Turbo C++ port note: indices are `unsigned long` (the 32 bit `unsigned` of
the cpp port, as `int` has 16 bits on Turbo C++ 3.0), as in VITRAL's
low-discrepancy sequences.
*/
class Sample4d {
  private:
    enum { DIMENSION = 4 };
    static const char *RANDOM_NAME;
    static const char *HALTON_NAME;
    static const char *SCRAMBLED_HALTON_NAME;
    static const char *SOBOL_NAME;
    static const char *ORIGINAL_FAURE_NAME;
    static const char *GENERALIZED_FAURE_NAME;
    static const char *NIEDERREITER_NAME;
    static const char *UNKNOWN_NAME;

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
    void sample4D(unsigned long index, double xi[DIMENSION]) const;
    void foldSample(double *xi1, double *xi2) const;
};

#endif
