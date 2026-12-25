//= References:                                                             =
//= [FAUR1982] Faure, Henri. "Discrepance de suites associees a un systeme  =
//=     de numeration (en dimension s)". Acta Arithmetica 41(4), 1982, pp.  =
//=     337-351.                                                            =
//= [TEZU1995] Tezuka, Shu. "Uniform Random Numbers: Theory and Practice".  =
//=     Kluwer, 1995, pp. 179-180 (generalized Faure sequences).            =
//= [FOX1986] Fox, Bennett L. "Algorithm 647: Implementation and Relative   =
//=     Efficiency of Quasirandom Sequence Generators". ACM Transactions on =
//=     Mathematical Software 12(4), 1986, pp. 362-376.                     =
//=     PDF: doc/references/[FOX1986]_*.pdf                                 =

#ifndef __FAURE__
#define __FAURE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/FaureVariant.h"

/**
Faure low-discrepancy sequences [FAUR1982] and generalized Faure sequences
[TEZU1995]: (0, s)-sequences in the prime base p, the first prime p >= s
[FOX1986]. Coordinate i of point n has the base-p digits y = C_i a mod p,
where a are the base-p digits of n and C_i is the generator matrix of the
coordinate:
- original: C_i[j][k] = binomial(k, j) i^(k - j) mod p (the i-th power of the
  transposed Pascal matrix),
- generalized: C_i = P^i (P^i)^T mod p, with P the lower triangular Pascal matrix.
As in [FOX1986], the first p^4 points are skipped: getPoint(seed) is the point
with index seed + p^4.

C++ port note: seeds, indices and the largest seed are `long` (the `int` of
the cpp port, as `int` has 16 bits on Turbo C++ 3.0); every index fits in 31
bits, so they are the same on every host. The skip, at most 11^4 - 1, and the
digits stay `int`.
*/
class Faure {
  private:
    enum {
        MAXIMUM_DIMENSION = 10,
        // Number of base-2 digits of MAXIMUM_INDEX, the most any supported base needs
        MAXIMUM_DIGITS = 31
    };
    // Largest index, seed + getSkip() + 1, of a generated point
    static const long MAXIMUM_INDEX;

    // Base of each dimension
    static const int BASE[MAXIMUM_DIMENSION];

    int dimension;
    FaureVariant variant;
    int base;
    int skip;
    int numberOfDigits;
    int generatorMatrix[MAXIMUM_DIMENSION][MAXIMUM_DIGITS][MAXIMUM_DIGITS];

    void setOriginalGeneratorMatrices();
    void setGeneralizedGeneratorMatrices();
    int powerModulo(int value, int exponent, int modulus) const;

  public:
    /** Dimension in [1, 10]; outside it, a fatal error */
    Faure(int dimension, FaureVariant variant);

    int getDimension() const;
    FaureVariant getVariant() const;
    int getBase() const;
    int getSkip() const;
    long getMaximumSeed() const;

    /** Writes the getDimension() coordinates of point seed + getSkip() + 1 into x */
    /// BORROW: `xRef`: valid during the call; never deleted here.
    void getPoint(long seed, double xRef[]) const;
};

#endif
