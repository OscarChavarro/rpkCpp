/**
Faure's low-discrepancy sequences
*/

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Faure.h"

// Definitions of the constants, needed when they are bound to a reference (C++11)
constexpr int Faure::MAXIMUM_DIMENSION;
constexpr int Faure::MAXIMUM_DIGITS;
constexpr int Faure::MAXIMUM_INDEX;

// Base of dimension s: the first prime p >= s [FOX1986] (2 for s = 1)
const int Faure::BASE[Faure::MAXIMUM_DIMENSION] = {2, 2, 3, 5, 5, 7, 7, 11, 11, 11};

Faure::Faure(int dimension, FaureVariant variant):
    dimension(dimension), variant(variant), base(), skip(), numberOfDigits(), generatorMatrix()
{
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("Faure", Logger::FATAL_ERROR, "Faure",
            java::String::format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
        this->dimension = 1;
    }
    base = BASE[this->dimension - 1];

    // Base-p digits of MAXIMUM_INDEX: enough for every index seed + skip + 1
    for ( int remaining = MAXIMUM_INDEX; remaining > 0; remaining /= base ) {
        numberOfDigits++;
    }

    // [FOX1986]: drop the first p^4 points
    skip = base * base * base * base - 1;

    if ( variant == FaureVariant::GENERALIZED ) {
        setGeneralizedGeneratorMatrices();
    } else {
        setOriginalGeneratorMatrices();
    }
}

int
Faure::getDimension() const {
    return dimension;
}

FaureVariant
Faure::getVariant() const {
    return variant;
}

int
Faure::getBase() const {
    return base;
}

int
Faure::getSkip() const {
    return skip;
}

int
Faure::getMaximumSeed() const {
    return MAXIMUM_INDEX - skip - 1;
}

/**
Original Faure generator matrices [FAUR1982]:
generatorMatrix[i][j][k] = binomial(k, j) i^(k - j) mod p for k >= j, else 0
*/
void
Faure::setOriginalGeneratorMatrices() {
    int binomial[MAXIMUM_DIGITS][MAXIMUM_DIGITS] = {};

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
                } else {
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
void
Faure::setGeneralizedGeneratorMatrices() {
    int P[MAXIMUM_DIGITS][MAXIMUM_DIGITS] = {};

    // Lower triangular Pascal matrix mod p
    for ( int j = 0; j < numberOfDigits; j++ ) {
        P[j][0] = 1;
        for ( int k = 1; k <= j; k++ ) {
            P[j][k] = (P[j - 1][k - 1] + P[j - 1][k]) % base;
        }
    }

    for ( int i = 0; i < dimension; i++ ) {
        for ( int m = 0; m < numberOfDigits; m++ ) {
            for ( int n = 0; n < numberOfDigits; n++ ) {
                const int Q = m < n ? m : n;
                int sum = 0;
                for ( int q = 0; q <= Q; q++ ) {
                    const int term = (P[m][q] * P[n][q]) % base;
                    sum = (sum + term * powerModulo(i, m + n - 2 * q, base)) % base;
                }
                generatorMatrix[i][m][n] = sum;
            }
        }
    }
}

/**
Coordinates are computed directly from the digits of the index, so any seed
in [0, getMaximumSeed()] can be requested in any order
*/
void
Faure::getPoint(int seed, double x[]) const {
    if ( seed < 0 || seed > getMaximumSeed() ) {
        Logger::reportMessage("Faure", Logger::FATAL_ERROR, "getPoint",
            java::String::format("Seed %d outside [0, %d]", seed, getMaximumSeed()));
        return;
    }

    int digit[MAXIMUM_DIGITS];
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
int
Faure::powerModulo(int value, int exponent, int modulus) const {
    int result = 1 % modulus;
    const int reducedValue = value % modulus;
    for ( int e = 0; e < exponent; e++ ) {
        result = (result * reducedValue) % modulus;
    }
    return result;
}
