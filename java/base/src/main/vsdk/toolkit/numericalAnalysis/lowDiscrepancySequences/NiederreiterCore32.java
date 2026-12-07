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

package vsdk.toolkit.numericalAnalysis.lowDiscrepancySequences;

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

Port note: this class is the cpp template NiederreiterCore<IndexType, 4,
NumberOfBits> for 32-bit unsigned indices (IndexType unsigned), kept in an
`int` and read as unsigned: comparisons use Integer.compareUnsigned and right
shifts are unsigned (>>>); sums, differences and negations wrap modulo
2^32 as in cpp. The out-parameters (IndexType *) are one-element holders.
NiederreiterCore32 and NiederreiterCore64 are the two instantiations used.
*/
final class NiederreiterCore32
{
    // Position of the bit b in the top 6 bits of (2^b * 0x03f79d71b4ca8b09), a
    // de Bruijn sequence: the index of the lowest set bit without a loop
    private static final int[] DE_BRUIJN_BIT_INDEX = {
        0, 1, 56, 2, 57, 49, 28, 3, 61, 58, 42, 50, 38, 29, 17, 4, 62, 47, 59, 36,
        45, 43, 51, 22, 53, 39, 33, 30, 24, 18, 12, 5, 63, 55, 48, 27, 60, 41, 37,
        16, 46, 35, 44, 21, 52, 32, 23, 11, 54, 26, 40, 15, 34, 20, 31, 10, 25, 14,
        19, 9, 13, 8, 7, 6
    };

    // Number of bits of a component (NumberOfBits)
    private final int numberOfBits;

    // Rows of the constant table of direction numbers given to the constructor
    private final int[][] directionNumbers;
    private final int skip;
    private final int nBitsPow;
    private final int nBitsPow1;

    /** Keeps a reference to directionNumbers, a constant table of 4 rows of numberOfBits entries */
    NiederreiterCore32(
        int[][] directionNumbers,
        int numberOfBits,
        int skip,
        int nBitsPow,
        int nBitsPow1)
    {
        this.directionNumbers = directionNumbers;
        this.numberOfBits = numberOfBits;
        this.skip = skip;
        this.nBitsPow = nBitsPow;
        this.nBitsPow1 = nBitsPow1;
    }

    /** Index of the lowest 1 bit of x (an unsigned 64-bit value), x != 0 */
    private int lowestSetBitIndex(long x)
    {
        return DE_BRUIJN_BIT_INDEX[(int)(((x & (~x + 1)) * 0x03f79d71b4ca8b09L) >>> 58)];
    }

    /** Component c of the point with the unskipped index i */
    private int component(int c, int i)
    {
        int value = 0;
        while ( i != 0 ) {
            value ^= directionNumbers[c][lowestSetBitIndex(Integer.toUnsignedLong(i))];
            i &= i - 1;
        }
        return value;
    }

    void sample(int n, int[] point)
    {
        int i = n + skip;
        int p0 = 0;
        int p1 = 0;
        int p2 = 0;
        int p3 = 0;
        // Visit only the 1 bits of i: lowest set bit, then clear it
        while ( i != 0 ) {
            final int bitIndex = lowestSetBitIndex(Integer.toUnsignedLong(i));
            p0 ^= directionNumbers[0][bitIndex];
            p1 ^= directionNumbers[1][bitIndex];
            p2 ^= directionNumbers[2][bitIndex];
            p3 ^= directionNumbers[3][bitIndex];
            i &= i - 1;
        }
        point[0] = p0;
        point[1] = p1;
        point[2] = p2;
        point[3] = p3;
    }

    /**
    Finds the next point following (direction > 0) or preceding (direction < 0)
    the point with index index[0], that one included, whose first two components
    lie in the dyadic box given by nmsb, msb1 and rmsb2:
    - component 0 has the same nmsb most significant bits as the base-2 radical
      inverse of msb1 (component 0 is the radical inverse of the index, so this
      fixes the nmsb least significant bits of the index to msb1);
    - component 1 has the same nmsb most significant bits as rmsb2.
    Note the difference between the specification of the two: it makes the
    search cheap. On success index[0] holds the index of the point found, its
    components are written to point and the result is true. The result is false
    when the search runs out of the NumberOfBits-bit index range; then index[0]
    and point are left unchanged
    */
    boolean nextInRange(
        int[] index,
        int direction,
        int nmsb,
        int msb1,
        int rmsb2,
        int[] point)
    {
        int step = 1 << nmsb;
        final int mask = step - 1;
        final int rmask = mask << (numberOfBits - nmsb);
        msb1 &= mask;
        rmsb2 &= rmask;

        int i = index[0] + skip;
        if ( direction >= 0 ) {
            i = ((Integer.compareUnsigned(i & mask, msb1) <= 0 ? i : i + mask) & ~mask) | msb1;
        }
        else {
            i = ((Integer.compareUnsigned(i & mask, msb1) >= 0 ? i : i - mask) & ~mask) | msb1;
            // Unsigned modular arithmetic: adding step goes down
            step = 0 - step;
        }

        // Component 1 of the candidate i; then only bits from nmsb up change
        int c = i;
        int component1 = component(1, i);
        boolean inRange = false;
        while ( !inRange ) {
            int diff = (i ^ c) >>> nmsb;
            int bitIndex = nmsb;
            while ( diff != 0 ) {
                if ( (diff & 1) != 0 ) {
                    component1 ^= directionNumbers[1][bitIndex];
                }
                diff >>>= 1;
                bitIndex++;
            }
            c = i;
            i += step;
            if ( Integer.compareUnsigned(i, nBitsPow) >= 0 ) {
                return false;
            }
            inRange = (component1 & rmask) == rmsb2;
        }

        sample(c - skip, point);
        index[0] = c - skip;
        return true;
    }

    /**
    The NumberOfBits-bit base-2 radical inverse of n: its bits mirrored
    */
    int radicalInverse(int n)
    {
        int inv = 0;
        int f = nBitsPow1;
        while ( n != 0 ) {
            if ( (n & 1) != 0 ) {
                inv |= f;
            }
            f >>>= 1;
            n >>>= 1;
        }
        return inv;
    }

    /**
    Folds a point of the unit square onto the standard triangle (0, 0), (1, 0),
    (0, 1), keeping the dyadic stratification: at each bit level where both
    coordinates have a 1, the lower bits of both are mirrored. The two least
    significant bits are set to 01 first, so the point is not on a cell boundary.
    xi1 and xi2 are one-element in/out holders
    */
    void foldSample(int[] xi1, int[] xi2)
    {
        int u = xi1[0];
        int v = xi2[0];
        int d;
        int m;

        u = (u & ~3) | 1;
        v = (v & ~3) | 1;
        d = (u & v) & ~1; // 1s where folding is needed

        m = nBitsPow; // Marks most significant bits
        while ( d != 0 ) {
            if ( (d & nBitsPow1) != 0 ) {
                u = (u & m) | (~(u - 1) & ~m);
                v = (v & m) | (~(v - 1) & ~m);
            }
            m |= m >>> 1;
            d <<= 1;
        }

        xi1[0] = u;
        xi2[0] = v;
    }
}
