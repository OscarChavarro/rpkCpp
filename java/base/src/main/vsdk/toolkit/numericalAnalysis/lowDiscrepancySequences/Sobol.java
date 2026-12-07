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

package vsdk.toolkit.numericalAnalysis.lowDiscrepancySequences;

import vsdk.toolkit.common.logging.Logger;

/**
Sobol' low-discrepancy sequence in base 2 [SOBO1967], up to 5 dimensions,
30 bits, with the Gray-code ordering of Antonov and Saleev [ANTO1979] as in
[BRAT1988]. The primitive polynomials and initial direction numbers are
chosen with SobolDirectionNumbers: the RenderPark set (all initial values 1,
so its first points are poor), or the set of [BRAT1988] and [JOE2003]. The
first SKIP + 1 = 65 points are dropped.
*/
public final class Sobol
{
    private static final int MAXIMUM_DIMENSION = 5;
    private static final int NUMBER_OF_BITS = 30;
    private static final int SKIP = 64;
    // Largest seed: the index seed + SKIP + 1, and so its Gray code, must fit
    // in NUMBER_OF_BITS bits, one direction number per bit
    private static final int MAXIMUM_SEED = (1 << NUMBER_OF_BITS) - 1 - SKIP - 1;
    // Number of sets of direction numbers in SobolDirectionNumbers
    private static final int NUMBER_OF_SETS = 2;
    // Largest degree of the polynomials used
    private static final int MAXIMUM_DEGREE = 5;

    // Primitive polynomials over GF(2), coefficients as bits (bit k: x^k),
    // per set and coordinate; 1 (degree 0) marks a coordinate whose direction
    // numbers are all 1
    private static final int[][] POLYNOMIAL = {
        // RENDERPARK
        {
            3, // x + 1
            7, // x^2 + x + 1
            11, // x^3 + x + 1
            19, // x^4 + x + 1
            37 // x^5 + x^2 + 1
        },
        // BRATLEY_FOX_JOE_KUO: Algorithm 659 POLY(2..5), after the all-ones coordinate
        {
            1, // Special case: all direction numbers 1
            3, // x + 1
            7, // x^2 + x + 1
            11, // x^3 + x + 1
            13 // x^3 + x^2 + 1
        }
    };

    // Degree of each polynomial
    private static final int[][] POLYNOMIAL_DEGREE = {
        {1, 2, 3, 4, 5},
        {0, 1, 2, 3, 3}
    };

    // Initial values m_1 .. m_d of each polynomial of degree d
    private static final int[][][] INITIAL_NUMBERS = {
        // RENDERPARK: every initial value is 1
        {
            {1, 0, 0, 0, 0},
            {1, 1, 0, 0, 0},
            {1, 1, 1, 0, 0},
            {1, 1, 1, 1, 0},
            {1, 1, 1, 1, 1}
        },
        // BRATLEY_FOX_JOE_KUO: Algorithm 659 VINIT(2..5, 1..3), unchanged in [JOE2003]
        {
            {0, 0, 0, 0, 0},
            {1, 0, 0, 0, 0},
            {1, 1, 0, 0, 0},
            {1, 3, 7, 0, 0},
            {1, 1, 5, 0, 0}
        }
    };

    // 1 / 2^NUMBER_OF_BITS
    private static final double RECIPROCAL = 1.0 / 1073741824.0;

    private final int dimension;
    private final SobolDirectionNumbers directionNumberSet;
    private final int[][] directionNumbers = new int[MAXIMUM_DIMENSION][NUMBER_OF_BITS];

    /**
    Dimension in [1, 5]; outside it, a fatal error.

    Direction numbers v[i][j] (the odd integers m_(j+1) of [BRAT1988]): for j < d
    the initial values of the set, for j >= d the recurrence of the primitive
    polynomial of degree d [SOBO1967], [BRAT1988]:
    v[j] = v[j - d] xor sum over k = 1..d of 2^k a_k v[j - k], a_k its coefficients
    (a_d = 1). A coordinate with polynomial degree 0 has every v[j] = 1
    */
    public Sobol(int dimension, SobolDirectionNumbers directionNumberSet)
    {
        this.directionNumberSet = directionNumberSet;
        if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "Sobol",
                String.format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
            this.dimension = 1;
        }
        else {
            this.dimension = dimension;
        }

        final int set = directionNumberSet == SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO ? 1 : 0;
        for ( int i = 0; i < this.dimension; i++ ) {
            final int d = POLYNOMIAL_DEGREE[set][i];
            if ( d == 0 ) {
                for ( int j = 0; j < NUMBER_OF_BITS; j++ ) {
                    directionNumbers[i][j] = 1;
                }
                continue;
            }
            for ( int j = 0; j < d; j++ ) {
                directionNumbers[i][j] = INITIAL_NUMBERS[set][i][j];
            }
            for ( int j = d; j < NUMBER_OF_BITS; j++ ) {
                directionNumbers[i][j] = directionNumbers[i][j - d];
                int save = POLYNOMIAL[set][i];
                int m = 1 << d;
                for ( int k = d; k > 0; k-- ) {
                    directionNumbers[i][j] = directionNumbers[i][j] ^ m * (save % 2) * directionNumbers[i][j - k];
                    save = save / 2;
                    m = m / 2;
                }
            }
        }
    }

    public int getDimension()
    {
        return dimension;
    }

    public SobolDirectionNumbers getDirectionNumberSet()
    {
        return directionNumberSet;
    }

    /** Number of leading points dropped: point seed is the one of index seed + getSkip() + 1 */
    public int getSkip()
    {
        return SKIP;
    }

    /** Largest seed getPoint accepts */
    public int getMaximumSeed()
    {
        return MAXIMUM_SEED;
    }

    /**
    Writes the getDimension() coordinates of point seed + getSkip() + 1 into x.

    The point with index n = seed + SKIP + 1 is the xor of the direction numbers
    selected by the bits of the Gray code of n, n xor (n >> 1) [ANTO1979]
    */
    public void getPoint(int seed, double[] x)
    {
        if ( seed < 0 || seed > MAXIMUM_SEED ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "getPoint",
                String.format("Seed %d outside [0, %d]", seed, MAXIMUM_SEED));
            return;
        }

        final int index = seed + SKIP + 1;
        for ( int i = 0; i < dimension; i++ ) {
            int coordinate = 0;
            int c = 1;
            int gray = index ^ (index >> 1);
            while ( gray != 0 ) {
                if ( (gray & 1) != 0 ) {
                    coordinate = coordinate ^ (directionNumbers[i][c - 1] << (NUMBER_OF_BITS - c));
                }
                c++;
                gray >>= 1;
            }
            x[i] = coordinate * RECIPROCAL;
        }
    }
}
