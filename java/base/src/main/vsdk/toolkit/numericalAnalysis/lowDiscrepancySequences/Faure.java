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

package vsdk.toolkit.numericalAnalysis.lowDiscrepancySequences;

import vsdk.toolkit.common.logging.Logger;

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
*/
public final class Faure
{
    private static final int MAXIMUM_DIMENSION = 10;
    // Number of base-2 digits of MAXIMUM_INDEX, the most any supported base needs
    private static final int MAXIMUM_DIGITS = 31;
    // Largest index, seed + getSkip() + 1, of a generated point
    private static final int MAXIMUM_INDEX = 2147483647;

    // Base of dimension s: the first prime p >= s [FOX1986] (2 for s = 1)
    private static final int[] BASE = {2, 2, 3, 5, 5, 7, 7, 11, 11, 11};

    private final int dimension;
    private final FaureVariant variant;
    private final int base;
    private final int skip;
    private final int numberOfDigits;
    private final int[][][] generatorMatrix = new int[MAXIMUM_DIMENSION][MAXIMUM_DIGITS][MAXIMUM_DIGITS];

    /** Dimension in [1, 10]; outside it, a fatal error */
    public Faure(int dimension, FaureVariant variant)
    {
        this.variant = variant;
        if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "Faure",
                String.format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
            this.dimension = 1;
        }
        else {
            this.dimension = dimension;
        }
        base = BASE[this.dimension - 1];

        // Base-p digits of MAXIMUM_INDEX: enough for every index seed + skip + 1
        int digits = 0;
        for ( int remaining = MAXIMUM_INDEX; remaining > 0; remaining /= base ) {
            digits++;
        }
        numberOfDigits = digits;

        // [FOX1986]: drop the first p^4 points
        skip = base * base * base * base - 1;

        if ( variant == FaureVariant.GENERALIZED ) {
            setGeneralizedGeneratorMatrices();
        }
        else {
            setOriginalGeneratorMatrices();
        }
    }

    public int getDimension()
    {
        return dimension;
    }

    public FaureVariant getVariant()
    {
        return variant;
    }

    public int getBase()
    {
        return base;
    }

    public int getSkip()
    {
        return skip;
    }

    public int getMaximumSeed()
    {
        return MAXIMUM_INDEX - skip - 1;
    }

    /**
    Original Faure generator matrices [FAUR1982]:
    generatorMatrix[i][j][k] = binomial(k, j) i^(k - j) mod p for k >= j, else 0
    */
    private void setOriginalGeneratorMatrices()
    {
        final int[][] binomial = new int[MAXIMUM_DIGITS][MAXIMUM_DIGITS];

        // binomial[k][j] = C(k, j) mod p (Pascal's triangle)
        for ( int k = 0; k < numberOfDigits; k++ ) {
            binomial[k][0] = 1;
            for ( int j = 1; j <= k; j++ ) {
                binomial[k][j] = (binomial[k - 1][j - 1] + binomial[k - 1][j]) % base;
            }
        }

        for ( int i = 0; i < dimension; i++ ) {
            for ( int j = 0; j < numberOfDigits; j++ ) {
                for ( int k = 0; k < numberOfDigits; k++ ) {
                    if ( k >= j ) {
                        generatorMatrix[i][j][k] = (binomial[k][j] * powerModulo(i, k - j, base)) % base;
                    }
                    else {
                        generatorMatrix[i][j][k] = 0;
                    }
                }
            }
        }
    }

    /**
    Generalized Faure generator matrices [TEZU1995, pp. 179-180]:
    generatorMatrix[i] = P^i (P^i)^T mod p, that is
    generatorMatrix[i][m][n] = sum over q <= min(m, n) of C(m, q) C(n, q) i^(m + n - 2q) mod p
    */
    private void setGeneralizedGeneratorMatrices()
    {
        final int[][] pascal = new int[MAXIMUM_DIGITS][MAXIMUM_DIGITS];

        // Lower triangular Pascal matrix mod p
        for ( int j = 0; j < numberOfDigits; j++ ) {
            pascal[j][0] = 1;
            for ( int k = 1; k <= j; k++ ) {
                pascal[j][k] = (pascal[j - 1][k - 1] + pascal[j - 1][k]) % base;
            }
        }

        for ( int i = 0; i < dimension; i++ ) {
            for ( int m = 0; m < numberOfDigits; m++ ) {
                for ( int n = 0; n < numberOfDigits; n++ ) {
                    final int last = m < n ? m : n;
                    int sum = 0;
                    for ( int q = 0; q <= last; q++ ) {
                        final int term = (pascal[m][q] * pascal[n][q]) % base;
                        sum = (sum + term * powerModulo(i, m + n - 2 * q, base)) % base;
                    }
                    generatorMatrix[i][m][n] = sum;
                }
            }
        }
    }

    /**
    Writes the getDimension() coordinates of point seed + getSkip() + 1 into x.

    Coordinates are computed directly from the digits of the index, so any seed
    in [0, getMaximumSeed()] can be requested in any order
    */
    public void getPoint(int seed, double[] x)
    {
        if ( seed < 0 || seed > getMaximumSeed() ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "getPoint",
                String.format("Seed %d outside [0, %d]", seed, getMaximumSeed()));
            return;
        }

        final int[] digit = new int[MAXIMUM_DIGITS];
        int remaining = seed + skip + 1;
        for ( int k = 0; k < numberOfDigits; k++ ) {
            digit[k] = remaining % base;
            remaining /= base;
        }

        for ( int i = 0; i < dimension; i++ ) {
            double xx = 0;
            for ( int j = numberOfDigits - 1; j >= 0; j-- ) {
                int y = 0;
                for ( int k = 0; k < numberOfDigits; k++ ) {
                    y = (y + generatorMatrix[i][j][k] * digit[k]) % base;
                }
                xx = xx / base + y;
            }
            x[i] = xx / base;
        }
    }

    /**
    value^exponent mod modulus in integers, with 0^0 = 1. Every intermediate
    value is below modulus^2, so it cannot overflow for the bases used here
    */
    private int powerModulo(int value, int exponent, int modulus)
    {
        int result = 1 % modulus;
        final int reducedValue = value % modulus;
        for ( int e = 0; e < exponent; e++ ) {
            result = (result * reducedValue) % modulus;
        }
        return result;
    }
}
