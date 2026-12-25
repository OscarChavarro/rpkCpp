/**
Faure's low-discrepancy sequences
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Faure.h"

const long Faure::MAXIMUM_INDEX = 2147483647L;

// Base of dimension s: the first prime p >= s [FOX1986] (2 for s = 1)
const int Faure::BASE[Faure::MAXIMUM_DIMENSION] = {2, 2, 3, 5, 5, 7, 7, 11, 11, 11};

Faure::Faure(int dimension, FaureVariant variant):
    dimension(dimension), variant(variant), base(0), skip(0), numberOfDigits(0)
{
    int i;
    int j;
    int k;
    long remaining;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        for ( j = 0; j < MAXIMUM_DIGITS; j++ ) {
            for ( k = 0; k < MAXIMUM_DIGITS; k++ ) {
                generatorMatrix[i][j][k] = 0;
            }
        }
    }
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("Faure", Logger::FATAL_ERROR, "Faure",
            String("Dimension ") + String::valueOf(dimension) + " outside [1, " +
            String::valueOf((int)MAXIMUM_DIMENSION) + "]");
        this->dimension = 1;
    }
    base = BASE[this->dimension - 1];

    // Base-p digits of MAXIMUM_INDEX: enough for every index seed + skip + 1
    for ( remaining = MAXIMUM_INDEX; remaining > 0; remaining /= base ) {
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

long
Faure::getMaximumSeed() const {
    return MAXIMUM_INDEX - skip - 1;
}

/**
Original Faure generator matrices [FAUR1982]:
generatorMatrix[i][j][k] = binomial(k, j) i^(k - j) mod p for k >= j, else 0
*/
void
Faure::setOriginalGeneratorMatrices() {
    int binomial[MAXIMUM_DIGITS][MAXIMUM_DIGITS];
    int i;
    int j;
    int k;

    for ( k = 0; k < MAXIMUM_DIGITS; k++ ) {
        for ( j = 0; j < MAXIMUM_DIGITS; j++ ) {
            binomial[k][j] = 0;
        }
    }

    // binomial[k][j] = C(k, j) mod p (Pascal's triangle)
    for ( k = 0; k < numberOfDigits; k++ ) {
        binomial[k][0] = 1;
        for ( j = 1; j <= k; j++ ) {
            binomial[k][j] = (binomial[k - 1][j - 1] + binomial[k - 1][j]) % base;
        }
    }

    for ( i = 0; i < dimension; i++ ) {
        for ( j = 0; j < numberOfDigits; j++ ) {
            for ( k = 0; k < numberOfDigits; k++ ) {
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
    int P[MAXIMUM_DIGITS][MAXIMUM_DIGITS];
    int i;
    int j;
    int k;
    int m;
    int n;
    int q;

    for ( j = 0; j < MAXIMUM_DIGITS; j++ ) {
        for ( k = 0; k < MAXIMUM_DIGITS; k++ ) {
            P[j][k] = 0;
        }
    }

    // Lower triangular Pascal matrix mod p
    for ( j = 0; j < numberOfDigits; j++ ) {
        P[j][0] = 1;
        for ( k = 1; k <= j; k++ ) {
            P[j][k] = (P[j - 1][k - 1] + P[j - 1][k]) % base;
        }
    }

    for ( i = 0; i < dimension; i++ ) {
        for ( m = 0; m < numberOfDigits; m++ ) {
            for ( n = 0; n < numberOfDigits; n++ ) {
                const int Q = m < n ? m : n;
                int sum = 0;
                for ( q = 0; q <= Q; q++ ) {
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
Faure::getPoint(long seed, double xRef[]) const {
    int digit[MAXIMUM_DIGITS];
    int i;
    int j;
    int k;

    if ( seed < 0 || seed > getMaximumSeed() ) {
        Logger::reportMessage("Faure", Logger::FATAL_ERROR, "getPoint",
            String("Seed ") + String::valueOf(seed) + " outside [0, " + String::valueOf(getMaximumSeed()) + "]");
        return;
    }

    long remaining = seed + skip + 1;
    for ( k = 0; k < numberOfDigits; k++ ) {
        digit[k] = (int)(remaining % base);
        remaining /= base;
    }

    for ( i = 0; i < dimension; i++ ) {
        double xx = 0;
        for ( j = numberOfDigits - 1; j >= 0; j-- ) {
            int y = 0;
            for ( k = 0; k < numberOfDigits; k++ ) {
                y = (y + generatorMatrix[i][j][k] * digit[k]) % base;
            }
            xx = xx / base + y;
        }
        xRef[i] = xx / base;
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
    int e;
    for ( e = 0; e < exponent; e++ ) {
        result = (result * reducedValue) % modulus;
    }
    return result;
}
