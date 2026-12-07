#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Sobol.h"

// Definitions of the constants, needed when they are bound to a reference (C++11)
constexpr int Sobol::MAXIMUM_DIMENSION;
constexpr int Sobol::NUMBER_OF_BITS;
constexpr int Sobol::SKIP;
constexpr int Sobol::MAXIMUM_SEED;
constexpr int Sobol::NUMBER_OF_SETS;
constexpr int Sobol::MAXIMUM_DEGREE;
constexpr double Sobol::RECIPROCAL;

const int Sobol::POLYNOMIAL[Sobol::NUMBER_OF_SETS][Sobol::MAXIMUM_DIMENSION] = {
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

const int Sobol::POLYNOMIAL_DEGREE[Sobol::NUMBER_OF_SETS][Sobol::MAXIMUM_DIMENSION] = {
    {1, 2, 3, 4, 5},
    {0, 1, 2, 3, 3}
};

const int Sobol::INITIAL_NUMBERS[Sobol::NUMBER_OF_SETS][Sobol::MAXIMUM_DIMENSION][Sobol::MAXIMUM_DEGREE] = {
    // RENDERPARK: every initial value is 1
    {
        {1},
        {1, 1},
        {1, 1, 1},
        {1, 1, 1, 1},
        {1, 1, 1, 1, 1}
    },
    // BRATLEY_FOX_JOE_KUO: Algorithm 659 VINIT(2..5, 1..3), unchanged in [JOE2003]
    {
        {},
        {1},
        {1, 1},
        {1, 3, 7},
        {1, 1, 5}
    }
};

/**
Direction numbers v[i][j] (the odd integers m_(j+1) of [BRAT1988]): for j < d
the initial values of the set, for j >= d the recurrence of the primitive
polynomial of degree d [SOBO1967], [BRAT1988]:
v[j] = v[j - d] xor sum over k = 1..d of 2^k a_k v[j - k], a_k its coefficients
(a_d = 1). A coordinate with polynomial degree 0 has every v[j] = 1
*/
Sobol::Sobol(int dimension, SobolDirectionNumbers directionNumberSet):
    dimension(dimension), directionNumberSet(directionNumberSet), directionNumbers()
{
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("Sobol", Logger::FATAL_ERROR, "Sobol",
            java::String::format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
        this->dimension = 1;
    }

    const int set = directionNumberSet == SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO ? 1 : 0;
    for ( int i = 0; i < this->dimension; i++ ) {
        const int d = POLYNOMIAL_DEGREE[set][i];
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

int
Sobol::getDimension() const {
    return dimension;
}

SobolDirectionNumbers
Sobol::getDirectionNumberSet() const {
    return directionNumberSet;
}

int
Sobol::getSkip() const {
    return SKIP;
}

int
Sobol::getMaximumSeed() const {
    return MAXIMUM_SEED;
}

/**
The point with index n = seed + SKIP + 1 is the xor of the direction numbers
selected by the bits of the Gray code of n, n xor (n >> 1) [ANTO1979]
*/
void
Sobol::getPoint(int seed, double x[]) const {
    if ( seed < 0 || seed > MAXIMUM_SEED ) {
        Logger::reportMessage("Sobol", Logger::FATAL_ERROR, "getPoint",
            java::String::format("Seed %d outside [0, %d]", seed, MAXIMUM_SEED));
        return;
    }

    const int index = seed + SKIP + 1;
    for ( int i = 0; i < dimension; i++ ) {
        int coordinate = 0;
        int c = 1;
        int gray = index ^ (index >> 1);
        while ( gray ) {
            if ( gray & 1 ) {
                coordinate = coordinate ^ (directionNumbers[i][c - 1] << (NUMBER_OF_BITS - c));
            }
            c++;
            gray >>= 1;
        }
        x[i] = coordinate * RECIPROCAL;
    }
}
