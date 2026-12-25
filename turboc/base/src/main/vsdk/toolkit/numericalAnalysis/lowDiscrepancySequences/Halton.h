//= References:                                                             =
//= [CORP1935a] van der Corput, Johannes G. "Verteilungsfunktionen (Erste   =
//=     Mitteilung)". Proceedings of the Koninklijke Akademie van           =
//=     Wetenschappen te Amsterdam 38, 1935, pp. 813-821.                   =
//=     PDF: doc/references/[CORP1935a]_*.pdf                               =
//= [HALT1960] Halton, John H. "On the efficiency of certain quasi-random   =
//=     sequences of points in evaluating multi-dimensional integrals".     =
//=     Numerische Mathematik 2(1), 1960, pp. 84-90.                        =
//=     PDF: doc/references/[HALT1960]_*.pdf                                =
//= [HALT1964] Halton, John H. and Smith, G. B. "Algorithm 247:             =
//=     Radical-inverse quasi-random point sequence". Communications of the =
//=     ACM 7(12), 1964, pp. 701-702.                                       =
//=     PDF: doc/references/[HALT1964]_*.pdf                                =

#ifndef __HALTON__
#define __HALTON__

#include "vsdk/toolkit/common/VSDK.h"

/**
Halton low-discrepancy sequence [HALT1960]: coordinate i of point n is the
radical inverse of n in the i-th prime base (2, 3, 5, ...), that is the base-b
digits of n mirrored around the radix point [HALT1964]. In base 2 it is the
van der Corput sequence [CORP1935a]. There is no skip: point 0 is the origin.

C++ port note: indices are `unsigned long` (the `unsigned` of the cpp port,
as `int` has 16 bits on Turbo C++ 3.0), taken modulo 2^32 as there, so hosts
with a 64 bit `long` give the same points.
*/
class Halton {
  private:
    // Largest dimension: one prime base per coordinate
    enum { MAXIMUM_DIMENSION = 10 };

    // Base of each coordinate: the first MAXIMUM_DIMENSION primes
    static const unsigned PRIMES[MAXIMUM_DIMENSION];

    int dimension;

  public:
    /** Dimension in [1, 10]; outside it, a fatal error */
    explicit Halton(int dimension);

    int getDimension() const;

    /** Base of coordinate i */
    unsigned getBase(int i) const;

    /** Radical inverse of index in the base of coordinate i */
    double getCoordinate(unsigned long index, int i) const;

    /** Writes the getDimension() coordinates of point index into x */
    /// BORROW: `xRef`: valid during the call; never deleted here.
    void getPoint(unsigned long index, double xRef[]) const;
};

#endif
