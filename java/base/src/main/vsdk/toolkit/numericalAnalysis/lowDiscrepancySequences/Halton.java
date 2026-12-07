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

package vsdk.toolkit.numericalAnalysis.lowDiscrepancySequences;

import vsdk.toolkit.common.logging.Logger;

/**
Halton low-discrepancy sequence [HALT1960]: coordinate i of point n is the
radical inverse of n in the i-th prime base (2, 3, 5, ...), that is the base-b
digits of n mirrored around the radix point [HALT1964]. In base 2 it is the
van der Corput sequence [CORP1935a]. There is no skip: point 0 is the origin.

Halton quasi Monte Carlo sample generator.

Port note: the index is the cpp `unsigned` (32 bits) kept in an int and read
as unsigned, so the indices 2^31 to 2^32 - 1 are the negative ints.
*/
public final class Halton
{
    // Largest dimension: one prime base per coordinate
    private static final int MAXIMUM_DIMENSION = 10;

    // Base of each coordinate: the first MAXIMUM_DIMENSION primes
    private static final int[] PRIMES = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

    private final int dimension;

    /** Dimension in [1, 10]; outside it, a fatal error */
    public Halton(int dimension)
    {
        if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "Halton",
                String.format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
            this.dimension = 1;
        }
        else {
            this.dimension = dimension;
        }
    }

    public int getDimension()
    {
        return dimension;
    }

    /** Base of coordinate i */
    public int getBase(int i)
    {
        return PRIMES[i];
    }

    /**
    Radical inverse of index (unsigned 32 bits) in the base of coordinate i.

    The digits are mirrored in integers: h holds the reversed digits and f the
    matching power of the base, so the result is the single rounding of h / f.
    For any index below 2^32 and the bases used here, h < f < 2^53, so h and f
    are exact doubles
    */
    public double getCoordinate(int index, int i)
    {
        final long base = PRIMES[i];
        long h = 0;
        long f = 1;
        for ( long remaining = Integer.toUnsignedLong(index); remaining > 0; remaining /= base ) {
            h = h * base + remaining % base;
            f *= base;
        }
        return (double)h / (double)f;
    }

    /** Writes the getDimension() coordinates of point index (unsigned 32 bits) into x */
    public void getPoint(int index, double[] x)
    {
        for ( int i = 0; i < dimension; i++ ) {
            x[i] = getCoordinate(index, i);
        }
    }
}
