//= References:                                                             =
//= [HALT1960] Halton, John H. "On the efficiency of certain quasi-random   =
//=     sequences of points in evaluating multi-dimensional integrals".     =
//=     Numerische Mathematik 2(1), 1960, pp. 84-90.                        =
//=     PDF: doc/references/[HALT1960]_*.pdf                                =
//= [KOCI1997] Kocis, Ladislav and Whiten, William J. "Computational        =
//=     investigations of low-discrepancy sequences". ACM Transactions on   =
//=     Mathematical Software 23(2), 1997, pp. 266-294.                     =
//=     PDF: doc/references/[KOCI1997]_*.pdf                                =

package vsdk.toolkit.numericalAnalysis.lowDiscrepancySequences;

import vsdk.toolkit.common.logging.Logger;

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

Port note: the index is the cpp `unsigned` (32 bits) kept in an int and read
as unsigned, so the indices 2^31 to 2^32 - 1 are the negative ints.
*/
public final class ScrambledHalton
{
    // Largest dimension: one prime base per coordinate
    private static final int MAXIMUM_DIMENSION = 10;

    // Base of each coordinate: the first MAXIMUM_DIMENSION primes
    private static final int[] PRIMES = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

    private final int dimension;

    // K for each coordinate: number of digits of 2^32 - 1 in its base
    private final int[] numberOfDigits = new int[MAXIMUM_DIMENSION];

    /** Dimension in [1, 10]; outside it, a fatal error */
    public ScrambledHalton(int dimension)
    {
        if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "ScrambledHalton",
                String.format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
            this.dimension = 1;
        }
        else {
            this.dimension = dimension;
        }
        for ( int i = 0; i < this.dimension; i++ ) {
            for ( long largest = 4294967295L; largest > 0; largest /= PRIMES[i] ) {
                numberOfDigits[i]++;
            }
        }
    }

    public int getDimension()
    {
        return dimension;
    }

    /**
    Writes the getDimension() coordinates of point index (unsigned 32 bits) into x.

    The folded digits are mirrored in integers: h holds them reversed and f is
    b^K, so each coordinate is the single rounding of h / f. With K digits of
    2^32 - 1, f = b^K < 2^35 for every base used, so h and f are exact doubles
    and h < f gives a coordinate in [0, 1)
    */
    public void getPoint(int index, double[] x)
    {
        for ( int i = 0; i < dimension; i++ ) {
            final long b = PRIMES[i];
            long h = 0;
            long f = 1;
            long remaining = Integer.toUnsignedLong(index);
            for ( int m = 0; m < numberOfDigits[i]; m++ ) {
                // Digit m of the index, zero past its most significant digit,
                // folded with Warnock's shift
                final long digit = (remaining % b + (long)m) % b;
                h = h * b + digit;
                f *= b;
                remaining /= b;
            }
            x[i] = (double)h / (double)f;
        }
    }
}
