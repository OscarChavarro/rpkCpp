//= References:                                                             =
//= [COOK1986] Cook, Robert L. "Stochastic sampling in computer graphics".  =
//=     ACM Transactions on Graphics 5(1), 1986, pp. 51-72.                  =
//= [COCH1977] Cochran, William G. Sampling Techniques, 3rd edition. John    =
//=     Wiley & Sons, 1977, chapter 5 (stratified random sampling).          =

#ifndef __STRATIFIED_SAMPLING_2_D__
#define __STRATIFIED_SAMPLING_2_D__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

/**
Stratified (jittered) sampling of the unit square [COCH1977], [COOK1986]: N
samples, one uniformly distributed in each cell of a grid of nx columns and
ny rows with nx ny = N: nx is the largest divisor of N not above the
ceiling of the square root of N (N = 16 gives 4 x 4, N = 12 gives 4 x 3,
N = 8 gives 2 x 4, and a prime N one column of N rows).

Each call to sample gives the next cell, column by column inside a row and
row by row, with a uniform point inside it. Once the N cells are used, and
always when N <= 0, the samples are uniform over the whole square.

The uniform numbers come from the shared Rand48 state (drand48), or from a
SplitMix64Sequence when one is given (two numbers per sample, x first).
Monte Carlo integrators use it to sample pixels, lights and directions.

An instance is used once: its cursor walks the cells.
*/
class StratifiedSampling2D {
  private:
    int xMaxStratum;
    int yMaxStratum;
    int xStratum;
    int yStratum;

    /// BORROW: `divs1Ref`, `divs2Ref`: valid during the call; never deleted here.
    static void getNumberOfDivisions(int samples, int *divs1Ref, int *divs2Ref);
    /// BORROW: `sequenceRef`: valid during the call; never deleted here.
    static double sampleUnitInterval(SplitMix64Sequence *sequenceRef);

  public:
    explicit StratifiedSampling2D(int nrSamples);

    /**
    Writes the next sample to x1 (horizontal) and x2 (vertical), drawing from
    sequence, or from Rand48::drand48 when sequence is null
    */
    /// BORROW: `x1Ref`, `x2Ref`, `sequenceRef`: valid during the call; never deleted here.
    void sample(double *x1Ref, double *x2Ref, SplitMix64Sequence *sequenceRef = NULL);
};

#endif
