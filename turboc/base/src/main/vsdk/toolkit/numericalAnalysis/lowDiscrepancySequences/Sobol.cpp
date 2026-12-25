#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Sobol.h"

const long Sobol::MAXIMUM_SEED = (1L << Sobol::NUMBER_OF_BITS) - 1 - Sobol::SKIP - 1;
const double Sobol::RECIPROCAL = 1.0 / 1073741824.0;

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

// C++ port note: the empty row of the cpp port ({}) is written {0}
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
        {0},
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
    dimension(dimension), directionNumberSet(directionNumberSet)
{
    int i;
    int j;
    int k;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        for ( j = 0; j < NUMBER_OF_BITS; j++ ) {
            directionNumbers[i][j] = 0;
        }
    }
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("Sobol", Logger::FATAL_ERROR, "Sobol",
            String("Dimension ") + String::valueOf(dimension) + " outside [1, " +
            String::valueOf((int)MAXIMUM_DIMENSION) + "]");
        this->dimension = 1;
    }

    const int set = directionNumberSet == SobolDirectionNumbers::BRATLEY_FOX_JOE_KUO ? 1 : 0;
    for ( i = 0; i < this->dimension; i++ ) {
        const int d = POLYNOMIAL_DEGREE[set][i];
        if ( d == 0 ) {
            for ( j = 0; j < NUMBER_OF_BITS; j++ ) {
                directionNumbers[i][j] = 1;
            }
            continue;
        }
        for ( j = 0; j < d; j++ ) {
            directionNumbers[i][j] = INITIAL_NUMBERS[set][i][j];
        }
        for ( j = d; j < NUMBER_OF_BITS; j++ ) {
            directionNumbers[i][j] = directionNumbers[i][j - d];
            int save = POLYNOMIAL[set][i];
            long m = 1L << d;
            for ( k = d; k > 0; k-- ) {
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

long
Sobol::getMaximumSeed() const {
    return MAXIMUM_SEED;
}

/**
The point with index n = seed + SKIP + 1 is the xor of the direction numbers
selected by the bits of the Gray code of n, n xor (n >> 1) [ANTO1979]
*/
void
Sobol::getPoint(long seed, double xRef[]) const {
    int i;

    if ( seed < 0 || seed > MAXIMUM_SEED ) {
        Logger::reportMessage("Sobol", Logger::FATAL_ERROR, "getPoint",
            String("Seed ") + String::valueOf(seed) + " outside [0, " + String::valueOf(MAXIMUM_SEED) + "]");
        return;
    }

    const long index = seed + SKIP + 1;
    for ( i = 0; i < dimension; i++ ) {
        long coordinate = 0;
        int c = 1;
        long gray = index ^ (index >> 1);
        while ( gray ) {
            if ( gray & 1 ) {
                coordinate = coordinate ^ (directionNumbers[i][c - 1] << (NUMBER_OF_BITS - c));
            }
            c++;
            gray >>= 1;
        }
        xRef[i] = coordinate * RECIPROCAL;
    }
}
