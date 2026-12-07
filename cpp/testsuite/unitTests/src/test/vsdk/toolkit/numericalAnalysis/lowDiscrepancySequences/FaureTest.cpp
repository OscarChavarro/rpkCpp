#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Faure.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"

// Documented limits of Faure: dimensions 1 to 10, indices seed + skip + 1 up to 2^31 - 1
const int MAXIMUM_DIMENSION = 10;
const long long MAXIMUM_INDEX = 2147483647;

/**
Independent oracle for the Faure sequences, written from the definitions with
exact integer arithmetic modulo the base p:
- original Faure [FAUR1982]: generator matrix of coordinate i is
  C_i[j][k] = binomial(k, j) * i^(k - j) mod p for k >= j, 0 below the diagonal;
- generalized Faure [TEZU1995, pp. 179-180]: C_i = P^i (P^i)^T mod p, with P
  the lower triangular Pascal matrix, that is
  C_i[m][n] = sum over q <= min(m, n) of binomial(m, q) binomial(n, q) i^(m + n - 2q).
The digits a_k of the index n give the digits y_j = sum over k of C_i[j][k] a_k mod p
of coordinate i, and the point is sum over j of y_j p^-(j + 1), evaluated with
the same Horner order as the generator, so equal digits give bit-identical doubles.
*/
class FaureOracle {
  public:
    FaureOracle(bool generalized, int dimension) :
        generalized(generalized), dimension(dimension), base(smallestPrimeAtLeast(dimension)),
        skip(integerPower(base, 4) - 1), numberOfDigits(digitsInBase(MAXIMUM_INDEX, base)),
        binomial(numberOfDigits, std::vector<long long>(numberOfDigits, 0)), generator(dimension) {
        for ( int m = 0; m < numberOfDigits; m++ ) {
            binomial[m][0] = 1;
            for ( int q = 1; q <= m; q++ ) {
                binomial[m][q] = (binomial[m - 1][q - 1] + binomial[m - 1][q]) % base;
            }
        }
        for ( int i = 0; i < dimension; i++ ) {
            generator[i].assign(numberOfDigits, std::vector<long long>(numberOfDigits, 0));
            for ( int j = 0; j < numberOfDigits; j++ ) {
                for ( int k = 0; k < numberOfDigits; k++ ) {
                    generator[i][j][k] = entry(i, j, k);
                }
            }
        }
    }

    int getBase() const {
        return base;
    }

    long long getSkip() const {
        return skip;
    }

    /**
    Point number `seed` of the sequence as the generator numbers it: the
    generator drops the first `skip` + 1 elements (index = seed + skip + 1).
    Indices go up to MAXIMUM_INDEX, so they have at most as many digits as it
    */
    std::vector<double> point(long long seed) const {
        std::vector<long long> digits(numberOfDigits);
        long long remaining = seed + skip + 1;
        for ( int k = 0; k < numberOfDigits; k++ ) {
            digits[k] = remaining % base;
            remaining /= base;
        }
        std::vector<double> x(dimension);
        for ( int i = 0; i < dimension; i++ ) {
            double horner = 0.0;
            for ( int j = numberOfDigits - 1; j >= 0; j-- ) {
                long long y = 0;
                for ( int k = 0; k < numberOfDigits; k++ ) {
                    y = (y + generator[i][j][k] * digits[k]) % base;
                }
                horner = horner / base + static_cast<double>(y);
            }
            x[i] = horner / base;
        }
        return x;
    }

  private:
    bool generalized;
    int dimension;
    int base;
    long long skip;
    int numberOfDigits;
    std::vector<std::vector<long long>> binomial;
    std::vector<std::vector<std::vector<long long>>> generator;

    long long powerModBase(long long b, int e) const {
        long long r = 1;
        for ( int t = 0; t < e; t++ ) {
            r = (r * b) % base;
        }
        return r;
    }

    long long entry(int i, int j, int k) const {
        if ( !generalized ) {
            return k >= j ? (binomial[k][j] * powerModBase(i, k - j)) % base : 0;
        }
        long long c = 0;
        const int last = j < k ? j : k;
        for ( int q = 0; q <= last; q++ ) {
            c = (c + binomial[j][q] * binomial[k][q] % base * powerModBase(i, j + k - 2 * q)) % base;
        }
        return c;
    }

    static int smallestPrimeAtLeast(int n) {
        int p = n < 2 ? 2 : n;
        for ( ;; p++ ) {
            bool isPrime = true;
            for ( int d = 2; d * d <= p; d++ ) {
                if ( p % d == 0 ) {
                    isPrime = false;
                }
            }
            if ( isPrime ) {
                return p;
            }
        }
    }

    static long long integerPower(long long b, int e) {
        long long r = 1;
        for ( int t = 0; t < e; t++ ) {
            r *= b;
        }
        return r;
    }

    static int digitsInBase(long long n, long long b) {
        int count = 0;
        while ( n > 0 ) {
            count++;
            n /= b;
        }
        return count;
    }
};

static FaureVariant
variantOf(int generalized) {
    return generalized ? FaureVariant::GENERALIZED : FaureVariant::ORIGINAL;
}

/**
Returns the number of seeds in [first, first + count) whose point differs
from the oracle, and the first one of them in firstWrong (-1 when none)
*/
static int
countWrongPoints(const Faure &faure, long long first, long long count, long long &firstWrong) {
    const int dimension = faure.getDimension();
    const FaureOracle oracle(faure.getVariant() == FaureVariant::GENERALIZED, dimension);
    int wrong = 0;
    firstWrong = -1;
    for ( long long seed = first; seed < first + count; seed++ ) {
        double x[MAXIMUM_DIMENSION];
        faure.getPoint(static_cast<int>(seed), x);
        const std::vector<double> expected = oracle.point(seed);
        bool same = true;
        for ( int i = 0; i < dimension; i++ ) {
            if ( x[i] != expected[i] ) {
                same = false;
            }
        }
        if ( !same ) {
            if ( firstWrong < 0 ) {
                firstWrong = seed;
            }
            wrong++;
        }
    }
    return wrong;
}

TEST(FaureTest, given_originalFaure_when_firstPointsGenerated_then_matchModularReference) {
    // 1. Arrange
    long long firstWrong;
    const Faure faure(4, FaureVariant::ORIGINAL);

    // 2. Action
    const int wrong = countWrongPoints(faure, 0, 20000, firstWrong);

    // 3. Assert
    EXPECT_EQ(wrong, 0) << "first wrong seed " << firstWrong;
}

TEST(FaureTest, given_generalizedFaure_when_firstPointsGenerated_then_matchModularReference) {
    // 1. Arrange
    long long firstWrong;
    const Faure faure(4, FaureVariant::GENERALIZED);

    // 2. Action
    const int wrong = countWrongPoints(faure, 0, 20000, firstWrong);

    // 3. Assert
    EXPECT_EQ(wrong, 0) << "first wrong seed " << firstWrong;
}

// Finding C2: i^(m + n - 2q) through a double power cast to int overflows
// (3^26 for dimension 4), which corrupted every point from seed ~3.9e5 on
TEST(FaureTest, given_generalizedFaure_when_seedAbove392098_then_matchModularReference) {
    // 1. Arrange
    long long firstWrong;
    const Faure faure(4, FaureVariant::GENERALIZED);

    // 2. Action
    const int wrong = countWrongPoints(faure, 390000, 5000, firstWrong);

    // 3. Assert
    EXPECT_EQ(wrong, 0) << "first wrong seed " << firstWrong;
}

// Finding C3: the generator entry was multiplied by the whole remaining index
// instead of its digit, which overflows int for indices above 2^31 / p
TEST(FaureTest, given_anyVariant_when_seedNear2pow31_then_matchModularReference) {
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        // 1. Arrange
        long long firstWrong;
        const Faure faure(4, variantOf(generalized));
        const long long last = faure.getMaximumSeed();

        // 2. Action
        const int wrong = countWrongPoints(faure, last - 2000, 2001, firstWrong);

        // 3. Assert
        EXPECT_EQ(wrong, 0) << (generalized ? "generalized" : "original") << ", first wrong seed " << firstWrong;
    }
}

// Finding C1 (shared static matrices: a generalized initialization left stale
// entries in a later original one) cannot happen with instances; this checks
// that two instances of different variants alive together stay independent
TEST(FaureTest, given_generalizedAndOriginalInstances_when_interleaved_then_eachMatchesItsReference) {
    // 1. Arrange
    long long firstWrong;
    const Faure generalized(4, FaureVariant::GENERALIZED);
    const Faure original(4, FaureVariant::ORIGINAL);

    // 2. Action
    int wrong = 0;
    for ( long long seed = 0; seed < 1000; seed += 100 ) {
        wrong += countWrongPoints(original, seed, 50, firstWrong);
        wrong += countWrongPoints(generalized, seed + 50, 50, firstWrong);
    }

    // 3. Assert
    EXPECT_EQ(wrong, 0) << "first wrong seed " << firstWrong;
}

TEST(FaureTest, given_everyDimension_when_pointsGenerated_then_matchModularReference) {
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            long long firstWrong;
            const Faure faure(dimension, variantOf(generalized));

            // 2. Action
            int wrong = countWrongPoints(faure, 0, 500, firstWrong);
            wrong += countWrongPoints(faure, 100000000, 100, firstWrong);

            // 3. Assert
            EXPECT_EQ(wrong, 0) << (generalized ? "generalized" : "original") << " dimension " << dimension
                                << ", first wrong seed " << firstWrong;
        }
    }
}

// [FOX1986]: the base is the smallest prime >= dimension (2 for dimension 1),
// and the first p^4 - 1 points are skipped
TEST(FaureTest, given_everyDimension_when_constructed_then_gettersDescribeTheSequence) {
    const int expectedBase[MAXIMUM_DIMENSION + 1] = {0, 2, 2, 3, 5, 5, 7, 7, 11, 11, 11};
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            const Faure faure(dimension, variantOf(generalized));
            const int p = expectedBase[dimension];

            // 3. Assert
            EXPECT_EQ(faure.getDimension(), dimension);
            EXPECT_EQ(faure.getVariant(), variantOf(generalized));
            EXPECT_EQ(faure.getBase(), p);
            EXPECT_EQ(faure.getSkip(), p * p * p * p - 1);
            EXPECT_EQ(faure.getMaximumSeed(), MAXIMUM_INDEX - faure.getSkip() - 1);
        }
    }
}

TEST(FaureTest, given_anyVariant_when_samePointRequestedTwice_then_identical) {
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        // 1. Arrange
        const Faure faure(4, variantOf(generalized));
        double first[4];
        double other[4];
        double again[4];
        faure.getPoint(123456, first);

        // 2. Action
        faure.getPoint(7, other);
        faure.getPoint(123456, again);

        // 3. Assert
        for ( int i = 0; i < 4; i++ ) {
            EXPECT_EQ(again[i], first[i]);
        }
    }
}

TEST(FaureTest, given_dimension4_when_pointsGenerated_then_allInUnitInterval) {
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        // 1. Arrange
        const Faure faure(4, variantOf(generalized));

        for ( int seed = 0; seed < 20000; seed++ ) {
            // 2. Action
            double x[4];
            faure.getPoint(seed, x);

            // 3. Assert
            for ( int i = 0; i < 4; i++ ) {
                ASSERT_GE(x[i], 0.0);
                ASSERT_LT(x[i], 1.0);
            }
        }
    }
}

/**
Faure sequences are (0, s)-sequences in base p [FAUR1982], [NIED1992 §4.1]:
every block of p^m consecutive points starting at a multiple of p^m is a
(0, m, s)-net, so for every pair of coordinates and every split m = d1 + d2,
each elementary interval of size p^-d1 x p^-d2 holds exactly one point
*/
TEST(FaureTest, given_everyDimension_when_alignedBlockOfPoints_then_eachElementaryIntervalHitOnce) {
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        for ( int dimension = 2; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            const Faure faure(dimension, variantOf(generalized));
            const int p = faure.getBase();
            // Largest block of at most 2048 points
            int m = 0;
            int n = 1;
            while ( n * p <= 2048 ) {
                n *= p;
                m++;
            }
            // Index = seed + skip + 1: first seed whose index is a multiple of n
            const long long firstIndex = ((faure.getSkip() + 1LL + n - 1) / n) * n;
            const int firstSeed = static_cast<int>(firstIndex - faure.getSkip() - 1);
            std::vector<std::vector<double>> points;
            for ( int seed = firstSeed; seed < firstSeed + n; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                faure.getPoint(seed, x);
                points.push_back(std::vector<double>(x, x + dimension));
            }

            // 2. Action and 3. Assert
            for ( int a = 0; a < dimension; a++ ) {
                for ( int b = a + 1; b < dimension; b++ ) {
                    for ( int d1 = 0; d1 <= m; d1++ ) {
                        int cellsA = 1;
                        for ( int t = 0; t < d1; t++ ) {
                            cellsA *= p;
                        }
                        const int cellsB = n / cellsA;
                        std::vector<int> hits(n, 0);
                        for ( int k = 0; k < n; k++ ) {
                            const int ca = static_cast<int>(points[k][a] * cellsA);
                            const int cb = static_cast<int>(points[k][b] * cellsB);
                            hits[ca * cellsB + cb]++;
                        }
                        for ( int c = 0; c < n; c++ ) {
                            ASSERT_EQ(hits[c], 1) << (generalized ? "generalized" : "original") << " dimension " << dimension
                                                  << " base " << p << " coordinates " << a << "," << b << " split " << d1
                                                  << "+" << (m - d1) << " cell " << c;
                        }
                    }
                }
            }
        }
    }
}

/**
Hashes of the first 20000 points of every dimension, taken from the static
implementation after the step 1b fixes, before the immutable redesign (1c)
*/
TEST(FaureTest, given_everyDimension_when_first20000PointsHashed_then_matchPreRedesignOutput) {
    const unsigned long long expected[2][MAXIMUM_DIMENSION] = {
        {0x7f9a2124ccd04184uLL, 0x336357693a4b3f15uLL, 0x0333dee750796a3buLL, 0x3da1150b8d307878uLL, 0xee2df981a8c3c376uLL,
         0x377f8d0627e15ad5uLL, 0xd1a54a4fab1af2a4uLL, 0xe41ea0ccbd3a4fd7uLL, 0xcb9ff96b2c904682uLL, 0xbddb9f313b7d4519uLL},
        {0x7f9a2124ccd04184uLL, 0x74c59cb1d6e1cc44uLL, 0x2f0c465d2765ccb7uLL, 0x16cd0b9b55a108e1uLL, 0x6e66fc591e652c41uLL,
         0xd2645e4172b9490cuLL, 0xa368343a570fb760uLL, 0x3d2ca21d19f94411uLL, 0xc2f543d9e33a83e9uLL, 0x906386fbf8f76e76uLL}
    };
    for ( int generalized = 0; generalized <= 1; generalized++ ) {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange
            const Faure faure(dimension, variantOf(generalized));
            CharacterizationHash hash;

            // 2. Action
            for ( int seed = 0; seed < 20000; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                faure.getPoint(seed, x);
                for ( int i = 0; i < dimension; i++ ) {
                    hash.addDouble(x[i]);
                }
            }

            // 3. Assert
            EXPECT_EQ(hash.getHash(), expected[generalized][dimension - 1])
                << (generalized ? "generalized" : "original") << " dimension " << dimension;
        }
    }
}

TEST(FaureTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    EXPECT_THROW(Faure(0, FaureVariant::ORIGINAL), VSDKFatalException);
    EXPECT_THROW(Faure(0, FaureVariant::GENERALIZED), VSDKFatalException);
    EXPECT_THROW(Faure(MAXIMUM_DIMENSION + 1, FaureVariant::ORIGINAL), VSDKFatalException);
    EXPECT_THROW(Faure(MAXIMUM_DIMENSION + 1, FaureVariant::GENERALIZED), VSDKFatalException);
}

TEST(FaureTest, given_seedOutsideRange_when_pointRequested_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const Faure faure(4, FaureVariant::ORIGINAL);
    const int last = faure.getMaximumSeed();
    double x[4];

    // 2. Action and 3. Assert
    EXPECT_THROW(faure.getPoint(-1, x), VSDKFatalException);
    EXPECT_NO_THROW(faure.getPoint(last, x));
    EXPECT_THROW(faure.getPoint(last + 1, x), VSDKFatalException);
}
