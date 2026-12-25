//= References:                                                             =
//= [HALT1960] Halton, John H. "On the efficiency of certain quasi-random   =
//=     sequences of points in evaluating multi-dimensional integrals".     =
//=     Numerische Mathematik 2(1), 1960, pp. 84-90.                        =
//=     PDF: doc/references/[HALT1960]_*.pdf                                =
//= [KOCI1997] Kocis, Ladislav and Whiten, William J. "Computational        =
//=     investigations of low-discrepancy sequences". ACM Transactions on   =
//=     Mathematical Software 23(2), 1997, pp. 266-294.                     =
//=     PDF: doc/references/[KOCI1997]_*.pdf                                =

#ifndef __SCRAMBLED_HALTON__
#define __SCRAMBLED_HALTON__

#include "vsdk/toolkit/common/VSDK.h"

/**
Scrambled (folded) Halton sequence: a generalized Halton sequence [HALT1960],
[KOCI1997] in which digit m of the index in base b, a_m, is replaced by
(a_m + m) mod b before the digits are mirrored about the radix point. The
folding is applied to a fixed number K of digits, those of the largest index
2^32 - 1 in base b, leading zeros of the index included: for each position
it is a permutation of the digits, so the first b^k points still fall one in
each interval [c b^-k, (c + 1) b^-k) of each coordinate (the
folding used to stop at the last nonzero digit of the index, so indices like
0 and 2 in base 2 gave the same point). The comment of the original code
attributes the folding to Warnock. Coordinate i uses the i-th prime base.
There is no skip.

C++ port note: indices are `unsigned long` (the `unsigned` of the cpp port,
as `int` has 16 bits on Turbo C++ 3.0), taken modulo 2^32 as there, so hosts
with a 64 bit `long` give the same points.
*/
class ScrambledHalton {
  private:
    // Largest dimension: one prime base per coordinate
    enum { MAXIMUM_DIMENSION = 10 };

    // Base of each coordinate: the first MAXIMUM_DIMENSION primes
    static const unsigned PRIMES[MAXIMUM_DIMENSION];

    int dimension;

    // K for each coordinate: number of digits of 2^32 - 1 in its base
    int numberOfDigits[MAXIMUM_DIMENSION];

  public:
    /** Dimension in [1, 10]; outside it, a fatal error */
    explicit ScrambledHalton(int dimension);

    int getDimension() const;

    /** Writes the getDimension() coordinates of point index into x */
    /// BORROW: `xRef`: valid during the call; never deleted here.
    void getPoint(unsigned long index, double xRef[]) const;
};

#endif
