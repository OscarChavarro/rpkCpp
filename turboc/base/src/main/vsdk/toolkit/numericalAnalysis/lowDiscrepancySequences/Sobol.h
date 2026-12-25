//= References:                                                             =
//= [SOBO1967] Sobol', Ilya M. "On the distribution of points in a cube and =
//=     the approximate evaluation of integrals". USSR Computational        =
//=     Mathematics and Mathematical Physics 7(4), 1967, pp. 86-112.        =
//= [ANTO1979] Antonov, I. A. and Saleev, V. M. "An economic method of      =
//=     computing LP-tau-sequences". USSR Computational Mathematics and     =
//=     Mathematical Physics 19(1), 1979, pp. 252-256.                      =
//= [BRAT1988] Bratley, Paul and Fox, Bennett L. "Algorithm 659:            =
//=     Implementing Sobol's quasirandom sequence generator". ACM           =
//=     Transactions on Mathematical Software 14(1), 1988, pp. 88-100.      =
//=     PDF: doc/references/[BRAT1988]_*.pdf                                =
//= [JOE2003] Joe, Stephen and Kuo, Frances Y. "Remark on Algorithm 659:    =
//=     Implementing Sobol's quasirandom sequence generator". ACM           =
//=     Transactions on Mathematical Software 29(1), 2003, pp. 49-57.       =
//=     PDF: doc/references/[JOE2003]_*.pdf                                 =

#ifndef __SOBOL__
#define __SOBOL__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/SobolDirectionNumbers.h"

/**
Sobol' low-discrepancy sequence in base 2 [SOBO1967], up to 5 dimensions,
30 bits, with the Gray-code ordering of Antonov and Saleev [ANTO1979] as in
[BRAT1988]. The primitive polynomials and initial direction numbers are
chosen with SobolDirectionNumbers: the RenderPark set (all initial values 1,
so its first points are poor), or the set of [BRAT1988] and [JOE2003]. The
first SKIP + 1 = 65 points are dropped.

C++ port note: seeds, the largest seed and the direction numbers are `long`
(the `int` of the cpp port, as `int` has 16 bits on Turbo C++ 3.0); every
value fits in 31 bits, so they are the same on every host.
*/
class Sobol {
  private:
    enum {
        MAXIMUM_DIMENSION = 5,
        NUMBER_OF_BITS = 30,
        SKIP = 64,
        // Number of sets of direction numbers in SobolDirectionNumbers
        NUMBER_OF_SETS = 2,
        // Largest degree of the polynomials used
        MAXIMUM_DEGREE = 5
    };

    // Largest seed: the index seed + SKIP + 1, and so its Gray code, must fit
    // in NUMBER_OF_BITS bits, one direction number per bit
    static const long MAXIMUM_SEED;

    // Primitive polynomials over GF(2), coefficients as bits (bit k: x^k),
    // per set and coordinate; 1 (degree 0) marks a coordinate whose direction
    // numbers are all 1
    static const int POLYNOMIAL[NUMBER_OF_SETS][MAXIMUM_DIMENSION];

    // Degree of each polynomial
    static const int POLYNOMIAL_DEGREE[NUMBER_OF_SETS][MAXIMUM_DIMENSION];

    // Initial values m_1 .. m_d of each polynomial of degree d
    static const int INITIAL_NUMBERS[NUMBER_OF_SETS][MAXIMUM_DIMENSION][MAXIMUM_DEGREE];

    // 1 / 2^NUMBER_OF_BITS
    static const double RECIPROCAL;

    int dimension;
    SobolDirectionNumbers directionNumberSet;
    long directionNumbers[MAXIMUM_DIMENSION][NUMBER_OF_BITS];

  public:
    /** Dimension in [1, 5]; outside it, a fatal error */
    Sobol(int dimension, SobolDirectionNumbers directionNumberSet);

    int getDimension() const;
    SobolDirectionNumbers getDirectionNumberSet() const;

    /** Number of leading points dropped: point seed is the one of index seed + getSkip() + 1 */
    int getSkip() const;

    /** Largest seed getPoint accepts */
    long getMaximumSeed() const;

    /** Writes the getDimension() coordinates of point seed + getSkip() + 1 into x */
    /// BORROW: `xRef`: valid during the call; never deleted here.
    void getPoint(long seed, double xRef[]) const;
};

#endif
