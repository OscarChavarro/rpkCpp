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

#ifndef __NIEDERREITER_63__
#define __NIEDERREITER_63__

#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/NiederreiterCore.txx"

/**
63-bit 4D base-2 Niederreiter sequence [NIED1988], [BRAT1992], with the
generator matrices of ACM TOMS Algorithm 738 [BRAT1994] (Philippe Bekaert,
RenderPark, Tue Nov 7 2000). Points are 63-bit integers per component: use
toUnitInterval to get coordinates in [0, 1). The first SKIP points are skipped, to
avoid the "initial zeroes" of the sequence.

Immutable: every method computes its result from its arguments.
*/
class Niederreiter63 {
  public:
    using Index = unsigned long long;

  private:
    // Dimension of the points
    static constexpr unsigned DIMEN = 4;

    // Number of bits of a component, the sign bit excluded
    static constexpr unsigned NBITS = 63;

    // Points skipped at the start of the sequence
    static constexpr Index SKIP = 4096;

    // 2^NBITS
    static constexpr Index NBITS_POW = (static_cast<Index>(1) << NBITS);

    // 2^(NBITS - 1)
    static constexpr Index NBITS_POW1 = (static_cast<Index>(1) << (NBITS - 1));

    // 1 / 2^NBITS: component to [0, 1) coordinate
    static constexpr double RECIP = 1.0 / 9223372036854775808.0;

    // 2^NBITS: [0, 1) coordinate to component
    static constexpr double RECIP1 = 9223372036854775808.0;

    // Direction numbers of the generator matrices of [BRAT1994]
    static const Index DIRECTION_NUMBERS[DIMEN][NBITS];

    NiederreiterCore<Index, DIMEN, NBITS> core;

  public:
    // A point: its DIMEN = 4 components, NBITS-bit integers
    using Point = Index[DIMEN];

    Niederreiter63();

    /** Number of components of a point: 4 */
    unsigned getDimension() const;

    /** Number of bits of a component: 63 */
    unsigned getNumberOfBits() const;

    /** Number of points skipped at the start of the sequence */
    Index getSkip() const;

    /**
    Coordinate of a component: component / 2^NBITS, in [0, 1]. A double has 53
    significant bits, so the components from 2^63 - 512 up give 1.0 (finding C23)
    */
    double toUnitInterval(Index component) const;

    /** Component of a coordinate in [0, 1): coordinate * 2^NBITS, truncated */
    Index fromUnitInterval(double coordinate) const;

    /** Writes the components of the point with the given index (skip excluded) */
    void getPoint(Index index, Point point) const;

    /**
    Searches the point following (direction > 0) or preceding (direction < 0)
    *index, that one included, whose first two components lie in the dyadic
    box of the nmsb most significant bits given by msb1 (bit-reversed) and
    rmsb2: see NiederreiterCore::nextInRange. Returns false, with *index and
    point unchanged, when the NBITS-bit index range is exhausted
    */
    bool getNextPointInRange(
        Index *index,
        int direction,
        int nmsb,
        Index msb1,
        Index rmsb2,
        Point point) const;

    /** NBITS-bit base-2 radical inverse of n */
    Index radicalInverse(Index n) const;

    /** Folds a point of the unit square onto the standard triangle (0, 0), (1, 0), (0, 1) */
    void foldSample(Index *xi1, Index *xi2) const;
};

#endif
