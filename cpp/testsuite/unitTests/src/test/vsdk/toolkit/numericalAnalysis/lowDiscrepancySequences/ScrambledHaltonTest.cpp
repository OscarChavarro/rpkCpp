#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.h"

namespace {

// Documented limit: dimensions 1 to 10, one prime base each
const int MAXIMUM_DIMENSION = 10;

const unsigned FIRST_PRIMES[MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

/**
Folded radical inverse: digit a_m of the index in base b becomes
(a_m + m) mod b before mirroring, for the K digits m = 0 .. K - 1 that the
largest index 2^32 - 1 has in base b (zeros past the most significant digit
of the index included). The point is the exact fraction
(sum of folded a_m b^(K-1-m)) / b^K, rounded once
*/
double
foldedRadicalInverseOracle(unsigned long long n, unsigned long long b) {
    // K: smallest power of b above 2^32 - 1
    int digits = 0;
    unsigned long long power = 1;
    while ( power <= 4294967295uLL ) {
        power *= b;
        digits++;
    }
    std::vector<unsigned long long> digitsOfIndex(digits, 0);
    for ( int m = 0; m < digits; m++, n /= b ) {
        digitsOfIndex[m] = n % b;
    }
    unsigned long long numerator = 0;
    for ( int m = 0; m < digits; m++ ) {
        numerator = numerator * b + (digitsOfIndex[m] + static_cast<unsigned long long>(m)) % b;
    }
    return static_cast<double>(numerator) / static_cast<double>(power);
}

}

TEST(ScrambledHaltonTest, given_everyDimension_when_constructed_then_dimensionKept) {
    for ( int dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++ ) {
        // 1. Arrange and 2. Action
        const ScrambledHalton scrambledHalton(dimension);

        // 3. Assert
        EXPECT_EQ(scrambledHalton.getDimension(), dimension);
    }
}

TEST(ScrambledHaltonTest, given_maximumDimension_when_pointsGenerated_then_matchFoldedRadicalInverse) {
    // 1. Arrange
    const ScrambledHalton scrambledHalton(MAXIMUM_DIMENSION);
    double x[MAXIMUM_DIMENSION];

    std::vector<unsigned> indices;
    for ( unsigned index = 0; index < 100000; index++ ) {
        indices.push_back(index);
    }
    for ( unsigned index = 4294967295u - 1000u; index != 0; index++ ) {
        indices.push_back(index);
    }

    for ( unsigned index : indices ) {
        // 2. Action
        scrambledHalton.getPoint(index, x);

        // 3. Assert
        for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
            ASSERT_EQ(x[i], foldedRadicalInverseOracle(index, FIRST_PRIMES[i]))
                << "index " << index << " coordinate " << i;
            ASSERT_GE(x[i], 0.0);
            ASSERT_LT(x[i], 1.0);
        }
    }
}

/**
A digit permutation per position, applied to a fixed number of digits, keeps
the first b^k points one in each interval [c b^-k, (c + 1) b^-k): each is a
distinct multiple of b^-k plus the same shift, below b^-k, from the folded
zeros of the positions k and above
*/
TEST(ScrambledHaltonTest, given_everyCoordinate_when_firstPowerOfBasePoints_then_oneInEachCell) {
    // 1. Arrange
    const ScrambledHalton scrambledHalton(MAXIMUM_DIMENSION);

    for ( int i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        const unsigned b = FIRST_PRIMES[i];
        unsigned cells = 1;
        while ( cells * b <= 4096 ) {
            cells *= b;
        }
        std::vector<int> hits(cells, 0);

        // 2. Action
        for ( unsigned index = 0; index < cells; index++ ) {
            double x[MAXIMUM_DIMENSION];
            scrambledHalton.getPoint(index, x);
            hits[static_cast<unsigned>(x[i] * cells)]++;
        }

        // 3. Assert
        for ( unsigned c = 0; c < cells; c++ ) {
            ASSERT_EQ(hits[c], 1) << "base " << b << " cell " << c;
        }
    }
}

// Finding C21: the folding stopped at the most significant nonzero digit, so
// in base 2 the indices 0 and 2 (digits 0 and 01, folded 0 and 00) gave 0
TEST(ScrambledHaltonTest, given_base2_when_indices0And2_then_differentPoints) {
    // 1. Arrange
    const ScrambledHalton scrambledHalton(1);
    double x0[1];
    double x2[1];

    // 2. Action
    scrambledHalton.getPoint(0, x0);
    scrambledHalton.getPoint(2, x2);

    // 3. Assert
    EXPECT_NE(x0[0], x2[0]);
    EXPECT_GT(x0[0], 0.0);
}

TEST(ScrambledHaltonTest, given_invalidDimension_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    EXPECT_THROW(ScrambledHalton(0), VSDKFatalException);
    EXPECT_THROW(ScrambledHalton(MAXIMUM_DIMENSION + 1), VSDKFatalException);
}
