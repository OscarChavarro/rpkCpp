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
//= [BEKA1999] Bekaert, Philippe. "Hierarchical and Stochastic Algorithms   =
//=     for Radiosity". PhD thesis, Katholieke Universiteit Leuven, 1999.   =

#ifndef __NIEDERREITER_CORE__
#define __NIEDERREITER_CORE__

#include "vsdk/toolkit/common/VSDK.h"

/**
Shared implementation of the 4D base-2 Niederreiter sequences [NIED1988] of
Niederreiter31 and Niederreiter63, with the generator matrices of [BRAT1994]
given as direction numbers: the point with index n is the xor of the
direction numbers selected by the bits of n + skip. Contrary to [BRAT1992],
the index is not transformed to its Gray code.

The core keeps no state: every method computes its result from its
arguments, so one instance may be shared by any number of threads.
The extensions for hierarchical stochastic radiosity (nextInRange,
foldSample) are Philippe Bekaert's (RenderPark, 1997-2000, see [BEKA1999]).

C++ port notes:
- Only the 31 bit sequence (Niederreiter31) exists in this port: there is no
  64 bit integer type on Turbo C++ 3.0, so Niederreiter63 is not ported.
- The cpp port takes the dimension and the number of bits as non-type
  template parameters; no class template of this port has them (legacy
  compilers), so the number of bits is a constructor argument, the
  dimension is always 4 (as the cpp port requires), and the direction
  numbers are given as a pointer to DIMENSION rows of numberOfBits entries.
- IndexType may be wider than the index of the cpp port (`unsigned long`
  for its `unsigned`, 64 bits on LP64 hosts): every sum, difference,
  complement and shift that may carry past the numberOfBits + 1 bits of the
  cpp index is reduced modulo 2^(numberOfBits + 1) (wrap), so the results
  are the same on every host.
- The index of the lowest set bit is found by halving the search range
  (16, 8, 4, 2, 1 bits) instead of the 64 bit de Bruijn multiplication of
  the cpp port, which needs a 64 bit integer; both give the same index.
*/
template <class IndexType>
class NiederreiterCore {
  public:
    // Number of components of a point
    enum { DIMENSION = 4 };

  private:
    // DIMENSION rows of numberOfBits direction numbers, of the constant table
    // given to the constructor
    /// BORROW: rows of the constant table of the caller; must outlive this object; never deleted
    /// here.
    const IndexType *directionNumbersRef;
    unsigned numberOfBits;
    IndexType skip;
    IndexType nBitsPow;
    IndexType nBitsPow1;
    // 2^(numberOfBits + 1) - 1: the bits of the index of the cpp port
    IndexType wordMask;

    /** x modulo 2^(numberOfBits + 1), as the unsigned arithmetic of the cpp port */
    IndexType wrap(IndexType x) const;

    /** Direction number of component c for the bit bitIndex */
    IndexType directionNumber(unsigned c, unsigned bitIndex) const;

    /** Index of the lowest 1 bit of x, x > 0 */
    unsigned lowestSetBitIndex(IndexType x) const;

    /** Component c of the point with the unskipped index i */
    IndexType component(unsigned c, IndexType i) const;

  public:
    /// BORROW: `directionNumbersRef`: kept in attribute `directionNumbersRef` (see its owner);
    /// never deleted here.
    NiederreiterCore(
        const IndexType *directionNumbersRef,
        unsigned numberOfBits,
        IndexType skip,
        IndexType nBitsPow,
        IndexType nBitsPow1);

    /// BORROW: `pointRef`: valid during the call; never deleted here.
    void sample(IndexType n, IndexType pointRef[]) const;

    /// BORROW: `indexRef`, `pointRef`: valid during the call; never deleted here.
    BOOLEAN nextInRange(
        IndexType *indexRef,
        int direction,
        int nmsb,
        IndexType msb1,
        IndexType rmsb2,
        IndexType pointRef[]) const;

    IndexType radicalInverse(IndexType n) const;

    /// BORROW: `xi1Ref`, `xi2Ref`: valid during the call; never deleted here.
    void foldSample(IndexType *xi1Ref, IndexType *xi2Ref) const;
};

template <class IndexType>
inline
NiederreiterCore<IndexType>::NiederreiterCore(
    const IndexType *directionNumbersRef,
    unsigned numberOfBits,
    IndexType skip,
    IndexType nBitsPow,
    IndexType nBitsPow1):
    directionNumbersRef(directionNumbersRef), numberOfBits(numberOfBits), skip(skip), nBitsPow(nBitsPow),
    nBitsPow1(nBitsPow1), wordMask((nBitsPow << 1) - 1)
{
}

template <class IndexType>
inline IndexType
NiederreiterCore<IndexType>::wrap(IndexType x) const {
    return x & wordMask;
}

/**
Row c, entry bitIndex of the table, read as the flat array of DIMENSION *
numberOfBits entries (as the two dimensional table of the cpp port is laid
out in memory)
*/
template <class IndexType>
inline IndexType
NiederreiterCore<IndexType>::directionNumber(unsigned c, unsigned bitIndex) const {
    return directionNumbersRef[c * numberOfBits + bitIndex];
}

template <class IndexType>
inline unsigned
NiederreiterCore<IndexType>::lowestSetBitIndex(IndexType x) const {
    unsigned bitIndex = 0;
    while ( (x & (IndexType)0xFFFFU) == 0 ) {
        x >>= 16;
        bitIndex += 16;
    }
    if ( (x & (IndexType)0xFFU) == 0 ) {
        x >>= 8;
        bitIndex += 8;
    }
    if ( (x & (IndexType)0xFU) == 0 ) {
        x >>= 4;
        bitIndex += 4;
    }
    if ( (x & (IndexType)0x3U) == 0 ) {
        x >>= 2;
        bitIndex += 2;
    }
    if ( (x & (IndexType)0x1U) == 0 ) {
        bitIndex += 1;
    }
    return bitIndex;
}

template <class IndexType>
inline IndexType
NiederreiterCore<IndexType>::component(unsigned c, IndexType i) const {
    IndexType value = 0;
    while ( i ) {
        value ^= directionNumber(c, lowestSetBitIndex(i));
        i &= i - 1;
    }
    return value;
}

template <class IndexType>
inline void
NiederreiterCore<IndexType>::sample(IndexType n, IndexType pointRef[]) const {
    IndexType i = wrap(n + skip);
    IndexType p0 = 0;
    IndexType p1 = 0;
    IndexType p2 = 0;
    IndexType p3 = 0;
    // Visit only the 1 bits of i: lowest set bit, then clear it
    while ( i ) {
        const unsigned bitIndex = lowestSetBitIndex(i);
        p0 ^= directionNumber(0, bitIndex);
        p1 ^= directionNumber(1, bitIndex);
        p2 ^= directionNumber(2, bitIndex);
        p3 ^= directionNumber(3, bitIndex);
        i &= i - 1;
    }
    pointRef[0] = p0;
    pointRef[1] = p1;
    pointRef[2] = p2;
    pointRef[3] = p3;
}

/**
Finds the next point following (direction > 0) or preceding (direction < 0)
the point with index *index, that one included, whose first two components
lie in the dyadic box given by nmsb, msb1 and rmsb2:
- component 0 has the same nmsb most significant bits as the base-2 radical
  inverse of msb1 (component 0 is the radical inverse of the index, so this
  fixes the nmsb least significant bits of the index to msb1);
- component 1 has the same nmsb most significant bits as rmsb2.
Note the difference between the specification of the two: it makes the
search cheap. On success *index holds the index of the point found, its
components are written to point and the result is true. The result is false
when the search runs out of the numberOfBits-bit index range; then *index
and point are left unchanged
*/
template <class IndexType>
inline BOOLEAN
NiederreiterCore<IndexType>::nextInRange(
    IndexType *indexRef,
    int direction,
    int nmsb,
    IndexType msb1,
    IndexType rmsb2,
    IndexType pointRef[]) const
{
    IndexType step = ((IndexType)1) << nmsb;
    const IndexType mask = step - 1;
    const IndexType rmask = mask << (numberOfBits - nmsb);
    msb1 &= mask;
    rmsb2 &= rmask;

    IndexType i = wrap(*indexRef + skip);
    if ( direction >= 0 ) {
        i = (((i & mask) <= msb1 ? i : wrap(i + mask)) & ~mask) | msb1;
    } else {
        i = (((i & mask) >= msb1 ? i : wrap(i - mask)) & ~mask) | msb1;
        // Unsigned modular arithmetic: adding step goes down
        step = wrap(((IndexType)0) - step);
    }

    // Component 1 of the candidate i; then only bits from nmsb up change
    IndexType c = i;
    IndexType component1 = component(1, i);
    BOOLEAN inRange = FALSE;
    while ( !inRange ) {
        IndexType diff = (i ^ c) >> nmsb;
        unsigned bitIndex = (unsigned)nmsb;
        while ( diff ) {
            if ( diff & 1 ) {
                component1 ^= directionNumber(1, bitIndex);
            }
            diff >>= 1;
            bitIndex++;
        }
        c = i;
        i = wrap(i + step);
        if ( i >= nBitsPow ) {
            return FALSE;
        }
        inRange = (component1 & rmask) == rmsb2 ? TRUE : FALSE;
    }

    sample(wrap(c - skip), pointRef);
    *indexRef = wrap(c - skip);
    return TRUE;
}

/**
The numberOfBits-bit base-2 radical inverse of n: its bits mirrored
*/
template <class IndexType>
inline IndexType
NiederreiterCore<IndexType>::radicalInverse(IndexType n) const {
    IndexType inv = 0;
    IndexType f = nBitsPow1;
    n = wrap(n);
    while ( n ) {
        if ( n & 1 ) {
            inv |= f;
        }
        f >>= 1;
        n >>= 1;
    }
    return inv;
}

/**
Folds a point of the unit square onto the standard triangle (0, 0), (1, 0),
(0, 1), keeping the dyadic stratification: at each bit level where both
coordinates have a 1, the lower bits of both are mirrored. The two least
significant bits are set to 01 first, so the point is not on a cell boundary
*/
template <class IndexType>
inline void
NiederreiterCore<IndexType>::foldSample(IndexType *xi1Ref, IndexType *xi2Ref) const {
    IndexType u = wrap(*xi1Ref);
    IndexType v = wrap(*xi2Ref);
    IndexType d;
    IndexType m;

    u = (u & ~((IndexType)3)) | 1;
    v = (v & ~((IndexType)3)) | 1;
    d = (u & v) & ~((IndexType)1); // 1s where folding is needed

    m = nBitsPow; // Marks most significant bits
    while ( d ) {
        if ( d & nBitsPow1 ) {
            u = wrap((u & m) | (~(u - 1) & ~m));
            v = wrap((v & m) | (~(v - 1) & ~m));
        }
        m |= m >> 1;
        d = wrap(d << 1);
    }

    *xi1Ref = u;
    *xi2Ref = v;
}

#endif
