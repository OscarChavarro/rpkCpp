#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Halton.h"

namespace {

// Documented limit: dimensions 1 to 10, one prime base each
const int MAXIMUM_DIMENSION = 10;

const unsigned FIRST_PRIMES[MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

/**
Radical inverse from its definition [CORP1935a], [HALT1960]: the base-b digits
a_0 a_1 ... a_{K-1} of n (least significant first) mirrored about the point,
sum of a_k b^-(k + 1), as the exact fraction (sum of a_k b^(K-1-k)) / b^K
*/
double
radicalInverseOracle(unsigned long long n, unsigned long long b) {
    std::vector<unsigned long long> digits;
    for ( ; n > 0; n /= b ) {
        digits.push_back(n % b);
    }
    unsigned long long numerator = 0;
    unsigned long long denominator = 1;
    for ( unsigned long long digit : digits ) {
        numerator = numerator * b + digit;
        denominator *= b;
    }
    return static_cast<double>(numerator) / static_cast<double>(denominator);
}

}

TEST(HaltonTest, given_everyDimension_when_constructed_then_basesAreTheFirstPrimes) {
    for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange and 2. Action
        const Halton halton(dimension);

        // 3. Assert
        EXPECT_EQ(halton.getDimension(), dimension);
        for ( int i = 0; i < dimension; i++ ) {
            EXPECT_EQ(halton.getBase(i), FIRST_PRIMES[i]);
        }
    }
}

TEST(HaltonTest, given_maximumDimension_when_coordinatesRequested_then_matchRadicalInverseDefinition) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    int wrong = 0;

    // 2. Action
    for ( unsigned index = 0; index < 100000; index++ ) {
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( halton.getCoordinate(index, i) != radicalInverseOracle(index, FIRST_PRIMES[i]) ) {
                wrong++;
            }
        }
    }
    for ( unsigned index = 4294967295u - 1000u; index != 0; index++ ) {
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            if ( halton.getCoordinate(index, i) != radicalInverseOracle(index, FIRST_PRIMES[i]) ) {
                wrong++;
            }
        }
    }

    // 3. Assert
    EXPECT_EQ(wrong, 0);
}

TEST(HaltonTest, given_anyIndex_when_pointRequested_then_equalsItsCoordinates) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);
    double x[MAXIMUM_DIMENSION];

    for ( unsigned index = 0; index < 5000; index += 7 ) {
        // 2. Action
        halton.getPoint(index, x);

        // 3. Assert
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            ASSERT_EQ(x[i], halton.getCoordinate(index, i)) << "index " << index << " coordinate " << i;
        }
    }
}

// Van der Corput property: the first b^k points are the b^k multiples of
// b^-k in [0, 1), one each (rounded to the nearest multiple: the doubles are
// those fractions up to rounding)
TEST(HaltonTest, given_everyBase_when_firstPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const Halton halton(MAXIMUM_DIMENSION);

    for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned b = halton.getBase(i);
        unsigned cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        std::vector<int> hits(cells, 0);

        // 2. Action
        for ( unsigned index = 0; index < cells; index++ ) {
            hits[static_cast<unsigned>(std::floor(halton.getCoordinate(index, i) * cells + 0.5))]++;
        }

        // 3. Assert
        for ( unsigned c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1) << "base " << b << " cell " << c;
        }
    }
}

/**
Hash of the 4D points for the indices below 2^20 and the last ones below
2^31 - 1, from the static implementation before the immutable redesign
*/
TEST(HaltonTest, given_dimension4_when_pointsHashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Halton halton(4);
    CharacterizationHash hash;
    double x[4];

    // 2. Action
    for ( unsigned index = 0; index < (1u << 20); index++ ) {
        halton.getPoint(index, x);
        for ( int i = 0; i < 4; i++ ) {
            hash.addDouble(x[i]);
        }
    }
    for ( unsigned index = 2147483647u - 1000u; index <= 2147483646u; index++ ) {
        halton.getPoint(index, x);
        for ( int i = 0; i < 4; i++ ) {
            hash.addDouble(x[i]);
        }
    }

    // 3. Assert
    EXPECT_EQ(hash.getHash(), 0xef2e33785d02e294uLL);
}

TEST(HaltonTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    EXPECT_THROW(Halton(0), VSDKFatalException);
    EXPECT_THROW(Halton(MAXIMUM_DIMENSION + 1), VSDKFatalException);
}
