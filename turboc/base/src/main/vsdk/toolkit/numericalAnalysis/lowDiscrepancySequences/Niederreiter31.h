//= References:                                                             =
//= [NIED1988] Niederreiter, Harald. "Low-discrepancy and low-dispersion    =
//=     sequences". Journal of Number Theory 30(1), 1988, pp. 51-70.        =
//= [BRAT1992] Bratley, Paul, Fox, Bennett L. and Niederreiter, Harald.     =
//=     "Implementation and tests of low-discrepancy sequences". ACM        =
//=     Transactions on Modeling and Computer Simulation 2(3), 1992, pp.    =
//=     195-213.                                                            =
//=     PDF: doc/references/[BRAT1992]_*.pdf                                =
//= [BRAT1994] Bratley, Paul, Fox, Bennett L. and Niederreiter, Harald.     =
//=     "Algorithm 738: Programs to generate Niederreiter's low-discrepancy =
//=     sequences". ACM Transactions on Mathematical Software 20(4), 1994,  =
//=     pp. 494-495.                                                        =
//=     PDF: doc/references/[BRAT1994]_*.pdf                                =

#ifndef __NIEDERREITER_31__
#define __NIEDERREITER_31__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/NiederreiterCore.txx"

/**
31-bit 4D base-2 Niederreiter sequence [NIED1988], [BRAT1992], with the
generator matrices of ACM TOMS Algorithm 738 [BRAT1994] (Philippe Bekaert,
RenderPark, Thu Oct 23 1997). Points are 31-bit integers per component: use
toUnitInterval to get coordinates in [0, 1). The first SKIP points are skipped, to
avoid the "initial zeroes" of the sequence.

Immutable: every method computes its result from its arguments.

C++ port notes:
- Index is `unsigned long` (the 32 bit `unsigned` of the cpp port, as `int`
  has 16 bits on Turbo C++ 3.0). Indices and components are taken modulo
  2^32 as there, so hosts with a 64 bit `long` give the same results.
- The 63 bit sequence of the cpp port (Niederreiter63) is not ported: Turbo
  C++ 3.0 has no 64 bit integer type.
- NBITS_POW, NBITS_POW1 (2^31 and 2^30 do not fit the 16 bit `int` of an
  enumerator on Turbo C++), RECIP and RECIP1 are static constants defined in
  Niederreiter31.cpp.
*/
class Niederreiter31 {
  public:
    typedef unsigned long Index;

  private:
    enum {
        // Dimension of the points
        DIMEN = 4,

        // Number of bits of a component, the sign bit excluded
        NBITS = 31,

        // Points skipped at the start of the sequence
        SKIP = 4096
    };

    // 2^NBITS
    static const Index NBITS_POW;

    // 2^(NBITS - 1)
    static const Index NBITS_POW1;

    // 1 / 2^NBITS: component to [0, 1) coordinate
    static const double RECIP;

    // 2^NBITS: [0, 1) coordinate to component
    static const double RECIP1;

    // Direction numbers of the generator matrices of [BRAT1994]
    static const Index DIRECTION_NUMBERS[DIMEN][NBITS];

    NiederreiterCore<Index> core;

  public:
    // A point: its DIMEN = 4 components, NBITS-bit integers
    typedef Index Point[DIMEN];

    Niederreiter31();

    /** Number of components of a point: 4 */
    unsigned getDimension() const;

    /** Number of bits of a component: 31 */
    unsigned getNumberOfBits() const;

    /** Number of points skipped at the start of the sequence */
    Index getSkip() const;

    /** Coordinate in [0, 1) of a component: component / 2^NBITS */
    double toUnitInterval(Index component) const;

    /** Component of a coordinate in [0, 1): coordinate * 2^NBITS, truncated */
    Index fromUnitInterval(double coordinate) const;

    /** Writes the components of the point with the given index (skip excluded) */
    void getPoint(Index index, Point point) const;

    /**
    Searches the point following (direction > 0) or preceding (direction < 0)
    *index, that one included, whose first two components lie in the dyadic
    box of the nmsb most significant bits given by msb1 (bit-reversed) and
    rmsb2: see NiederreiterCore::nextInRange. Returns FALSE, with *index and
    point unchanged, when the NBITS-bit index range is exhausted
    */
    /// BORROW: `indexRef`: valid during the call; never deleted here.
    BOOLEAN getNextPointInRange(
        Index *indexRef,
        int direction,
        int nmsb,
        Index msb1,
        Index rmsb2,
        Point point) const;

    /** NBITS-bit base-2 radical inverse of n */
    Index radicalInverse(Index n) const;

    /** Folds a point of the unit square onto the standard triangle (0, 0), (1, 0), (0, 1) */
    /// BORROW: `xi1Ref`, `xi2Ref`: valid during the call; never deleted here.
    void foldSample(Index *xi1Ref, Index *xi2Ref) const;
};

#endif
