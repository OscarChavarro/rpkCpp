#include <gtest/gtest.h>
#include <vector>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Sobol.h"

namespace {

// Documented limits: 5 dimensions, 30 bits, 65 leading points dropped
const int MAXIMUM_DIMENSION = 5;
const int NUMBER_OF_BITS = 30;
const int SKIP = 64;

const SobolDirectionNumbers BOTH_SETS[2] = {SobolDirectionNumbers::RENDERPARK, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO};

/**
Point of the sequence from the definition [SOBO1967], [BRAT1988], [JOE2003]:
for the primitive polynomial x^d + a_1 x^(d-1) + ... + a_(d-1) x + 1 of
coordinate i, m_1..m_d are the initial values of the set and
  m_j = 2 a_1 m_(j-1) xor 4 a_2 m_(j-2) xor ... xor 2^(d-1) a_(d-1) m_(j-d+1)
        xor 2^d m_(j-d) xor m_(j-d);
a coordinate of degree 0 has every m_j = 1. Coordinate i is the xor of
m_j 2^-j over the 1 bits j of the Gray code of the index seed + 65.
The polynomials and initial values are written here from [BRAT1988] and the
Algorithm 659 data (POLY, VINIT), independently of the generator's tables
*/
class SobolOracle {
  public:
    SobolOracle(int dimension, SobolDirectionNumbers set): dimension(dimension), m() {
        // RENDERPARK: x + 1, x^2 + x + 1, x^3 + x + 1, x^4 + x + 1, x^5 + x^2 + 1, all m_k = 1.
        // BRATLEY_FOX_JOE_KUO: all-ones coordinate, then x + 1, x^2 + x + 1,
        // x^3 + x + 1, x^3 + x^2 + 1 with VINIT rows (1), (1, 1), (1, 3, 7), (1, 1, 5).
        // interior[i][k - 1] is a_k, the coefficient of x^(d - k)
        const bool renderPark = set == SobolDirectionNumbers::RENDERPARK;
        const int degreeRenderPark[MAXIMUM_DIMENSION] = {1, 2, 3, 4, 5};
        const int interiorRenderPark[MAXIMUM_DIMENSION][4] = {{0}, {1}, {0, 1}, {0, 0, 1}, {0, 0, 1, 0}};
        const int degreeBratleyFox[MAXIMUM_DIMENSION] = {0, 1, 2, 3, 3};
        const int interiorBratleyFox[MAXIMUM_DIMENSION][4] = {{0}, {0}, {1}, {0, 1}, {1, 0}};
        const long long initialBratleyFox[MAXIMUM_DIMENSION][5] = {{0}, {1}, {1, 1}, {1, 3, 7}, {1, 1, 5}};
        for ( int i = 0; i < dimension; i++ ) {
            const int d = renderPark ? degreeRenderPark[i] : degreeBratleyFox[i];
            for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( d == 0 ) {
                    m[i][j] = 1;
                    continue;
                }
                if ( j <= d ) {
                    m[i][j] = renderPark ? 1 : initialBratleyFox[i][j - 1];
                    continue;
                }
                long long value = m[i][j - d] ^ (m[i][j - d] << d);
                for ( int k = 1; k < d; k++ ) {
                    if ( renderPark ? interiorRenderPark[i][k - 1] : interiorBratleyFox[i][k - 1] ) {
                        value ^= m[i][j - k] << k;
                    }
                }
                m[i][j] = value;
            }
        }
    }

    long long getM(int i, int j) const {
        return m[i][j];
    }

    void point(int seed, double x[]) const {
        const unsigned n = static_cast<unsigned>(seed) + SKIP + 1;
        const unsigned gray = n ^ (n >> 1);
        for ( int i = 0; i < dimension; i++ ) {
            // Fixed point with NUMBER_OF_BITS fraction bits: m_j 2^-j = m_j 2^(B - j) / 2^B
            long long sum = 0;
            for ( int j = 1; j <= NUMBER_OF_BITS; j++ ) {
                if ( (gray >> (j - 1)) & 1 ) {
                    sum ^= m[i][j] << (NUMBER_OF_BITS - j);
                }
            }
            x[i] = static_cast<double>(sum) / static_cast<double>(1LL << NUMBER_OF_BITS);
        }
    }

  private:
    int dimension;
    long long m[MAXIMUM_DIMENSION][NUMBER_OF_BITS + 1];
};

/** First seed whose index seed + 65 has the Gray code 2^(j - 1), or -1 */
int
seedOfGrayBit(int j) {
    unsigned index = 0;
    while ( (index ^ (index >> 1)) != (1u << (j - 1)) ) {
        index++;
    }
    return static_cast<int>(index) - SKIP - 1;
}

}

TEST(SobolTest, given_everyDimensionAndSet_when_constructed_then_gettersDescribeTheSequence) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
            // 1. Arrange and 2. Action
            const Sobol sobol(dimension, set);

            // 3. Assert
            EXPECT_EQ(sobol.getDimension(), dimension);
            EXPECT_EQ(sobol.getDirectionNumberSet(), set);
            EXPECT_EQ(sobol.getSkip(), SKIP);
            EXPECT_EQ(sobol.getMaximumSeed(), (1 << NUMBER_OF_BITS) - 1 - SKIP - 1);
        }
    }
}

TEST(SobolTest, given_eachSet_when_pointsGenerated_then_matchRecurrenceDefinition) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        const SobolOracle oracle(MAXIMUM_DIMENSION, set);
        std::vector<int> seeds;
        for ( int seed = 0; seed < 100000; seed++ ) {
            seeds.push_back(seed);
        }
        for ( int seed = sobol.getMaximumSeed() - 1000; seed <= sobol.getMaximumSeed(); seed++ ) {
            seeds.push_back(seed);
        }

        for ( int seed : seeds ) {
            // 2. Action
            double x[MAXIMUM_DIMENSION];
            double expected[MAXIMUM_DIMENSION];
            sobol.getPoint(seed, x);
            oracle.point(seed, expected);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                ASSERT_EQ(x[i], expected[i]) << "set " << static_cast<int>(set) << " seed " << seed << " coordinate " << i;
            }
        }
    }
}

/**
Coordinate i alone, at the seed whose Gray code index is 2^(j-1), is the
direction number m_j 2^-j. RenderPark set, first coordinate: polynomial
x + 1 with m_1 = 1 gives m = 1, 3, 5, 15, 17, 51 (the Pascal triangle mod 2)
*/
TEST(SobolTest, given_renderParkSet_when_firstGrayBitsSet_then_directionNumbersOfPolynomialXPlus1) {
    // 1. Arrange
    const Sobol sobol(1, SobolDirectionNumbers::RENDERPARK);
    const long long expected[6] = {1, 3, 5, 15, 17, 51};

    for ( int j = 1; j <= 6; j++ ) {
        // 2. Action
        const int seed = seedOfGrayBit(j);
        if ( seed < 0 ) {
            continue;
        }
        double x[1];
        sobol.getPoint(seed, x);

        // 3. Assert
        EXPECT_EQ(x[0], static_cast<double>(expected[j - 1]) / static_cast<double>(1LL << j)) << "m_" << j;
    }
}

/**
[BRAT1988] section 2, worked example with the polynomial x^3 + x + 1 and
m_1, m_2, m_3 = 1, 3, 7: the recurrence gives m_4 = 5 and m_5 = 7 (v_4 =
0.0101, v_5 = 0.00111 in binary). In the Bratley-Fox set that polynomial is
coordinate 4
*/
TEST(SobolTest, given_bratleyFoxSet_when_directionNumbersOfX3PlusXPlus1_then_matchWorkedExample) {
    // 1. Arrange
    const Sobol sobol(4, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    const long long expected[5] = {1, 3, 7, 5, 7};

    for ( int j = 1; j <= 5; j++ ) {
        // 2. Action
        const int seed = seedOfGrayBit(j);
        if ( seed < 0 ) {
            continue;
        }
        double x[4];
        sobol.getPoint(seed, x);

        // 3. Assert
        EXPECT_EQ(x[3], static_cast<double>(expected[j - 1]) / static_cast<double>(1LL << j)) << "m_" << j;
    }
    // The oracle's recurrence gives the same numbers, for every j
    const SobolOracle oracle(4, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    for ( int j = 1; j <= 5; j++ ) {
        EXPECT_EQ(oracle.getM(3, j), expected[j - 1]) << "m_" << j;
    }
}

// The first coordinate of the Bratley-Fox set (every m_j = 1) is the van der
// Corput sequence of the Gray code index
TEST(SobolTest, given_bratleyFoxSet_when_firstCoordinate_then_radicalInverseOfGrayIndex) {
    // 1. Arrange
    const Sobol sobol(1, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);

    for ( int seed = 0; seed < 100000; seed++ ) {
        // 2. Action
        double x[1];
        sobol.getPoint(seed, x);

        // 3. Assert
        const unsigned n = static_cast<unsigned>(seed) + SKIP + 1;
        unsigned gray = n ^ (n >> 1);
        double expected = 0.0;
        double f = 0.5;
        for ( int k = 0; k < NUMBER_OF_BITS; k++, gray >>= 1, f *= 0.5 ) {
            expected += (gray & 1) * f;
        }
        ASSERT_EQ(x[0], expected) << "seed " << seed;
    }
}

/**
Sobol sequences are (t, s)-sequences in base 2: every aligned block of 2^k
points has one point in each of the 2^k cells of each 1D projection
*/
TEST(SobolTest, given_eachSetAndCoordinate_when_alignedBlockOfPoints_then_oneInEachCell) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        const int n = 1024;
        // Index seed + SKIP + 1 multiple of n
        const int firstSeed = n - SKIP - 1;

        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            std::vector<int> hits(n, 0);

            // 2. Action
            for ( int seed = firstSeed; seed < firstSeed + n; seed++ ) {
                double x[MAXIMUM_DIMENSION];
                sobol.getPoint(seed, x);
                hits[static_cast<int>(x[i] * n)]++;
            }

            // 3. Assert
            for ( int c = 0; c < n; c++ ) {
                ASSERT_EQ(hits[c], 1) << "set " << static_cast<int>(set) << " coordinate " << i << " cell " << c;
            }
        }
    }
}

TEST(SobolTest, given_eachSet_when_pointsGenerated_then_allInUnitInterval) {
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        // 1. Arrange
        const Sobol sobol(MAXIMUM_DIMENSION, set);
        double x[MAXIMUM_DIMENSION];

        for ( int seed = 0; seed < 100000; seed++ ) {
            // 2. Action
            sobol.getPoint(seed, x);

            // 3. Assert
            for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
                ASSERT_GE(x[i], 0.0);
                ASSERT_LT(x[i], 1.0);
            }
        }
    }
}

// Hashes of the first 200000 points from the static implementation before plan
// step 1c, which always used the RenderPark set
TEST(SobolTest, given_renderParkSet_when_pointsHashed_then_matchPreRedesignOutput) {
    const unsigned long long expected[MAXIMUM_DIMENSION] = {
        0xab2f319384fce390uLL, 0x24a356dc78d43f78uLL, 0xae676b962f51d4f8uLL, 0x7d447e553fff737auLL, 0x08b154c2e427e245uLL
    };
    for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange
        const Sobol sobol(dimension, SobolDirectionNumbers::RENDERPARK);
        CharacterizationHash hash;
        double x[MAXIMUM_DIMENSION];

        // 2. Action
        for ( int seed = 0; seed < 200000; seed++ ) {
            sobol.getPoint(seed, x);
            for ( int i = 0; i < dimension; i++ ) {
                hash.addDouble(x[i]);
            }
        }

        // 3. Assert
        EXPECT_EQ(hash.getHash(), expected[dimension - 1]) << "dimension " << dimension;
    }
}

// Finding C20: seeds up to 2^31 - 66 were accepted, but an index of 2^30 or
// more reads a direction number past the NUMBER_OF_BITS of each coordinate
TEST(SobolTest, given_maximumSeed_when_indexComputed_then_fitsNumberOfBits) {
    // 1. Arrange and 2. Action
    const Sobol sobol(1, SobolDirectionNumbers::RENDERPARK);
    const long long lastIndex = static_cast<long long>(sobol.getMaximumSeed()) + sobol.getSkip() + 1;

    // 3. Assert
    EXPECT_EQ(lastIndex, (1LL << NUMBER_OF_BITS) - 1);
}

TEST(SobolTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    for ( SobolDirectionNumbers set : BOTH_SETS ) {
        EXPECT_THROW(Sobol(0, set), VSDKFatalException);
        EXPECT_THROW(Sobol(MAXIMUM_DIMENSION + 1, set), VSDKFatalException);
    }
}

TEST(SobolTest, given_seedOutsideRange_when_pointRequested_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const Sobol sobol(2, SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO);
    double x[2];

    // 2. Action and 3. Assert
    EXPECT_THROW(sobol.getPoint(-1, x), VSDKFatalException);
    EXPECT_NO_THROW(sobol.getPoint(sobol.getMaximumSeed(), x));
    EXPECT_THROW(sobol.getPoint(sobol.getMaximumSeed() + 1, x), VSDKFatalException);
}
