/**
Scrambled Halton quasi-Monte Carlo sample sequence
*/

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.h"

// Definition of the constant, needed when it is bound to a reference (C++11)
constexpr int ScrambledHalton::MAXIMUM_DIMENSION;

const unsigned ScrambledHalton::PRIMES[ScrambledHalton::MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

ScrambledHalton::ScrambledHalton(int dimension): dimension(dimension), numberOfDigits() {
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("ScrambledHalton", Logger::FATAL_ERROR, "ScrambledHalton",
            java::String::format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
        this->dimension = 1;
    }
    for ( int i = 0; i < this->dimension; i++ ) {
        for ( unsigned long long largest = 4294967295uLL; largest > 0; largest /= PRIMES[i] ) {
            numberOfDigits[i]++;
        }
    }
}

int
ScrambledHalton::getDimension() const {
    return dimension;
}

/**
The folded digits are mirrored in integers: h holds them reversed and f is
b^K, so each coordinate is the single rounding of h / f. With K digits of
2^32 - 1, f = b^K < 2^35 for every base used, so h and f are exact doubles
and h < f gives a coordinate in [0, 1)
*/
void
ScrambledHalton::getPoint(unsigned index, double x[]) const {
    for ( int i = 0; i < dimension; i++ ) {
        const unsigned long long b = PRIMES[i];
        unsigned long long h = 0;
        unsigned long long f = 1;
        unsigned long long remaining = index;
        for ( int m = 0; m < numberOfDigits[i]; m++ ) {
            // Digit m of the index, zero past its most significant digit,
            // folded with Warnock's shift
            const unsigned long long digit = (remaining % b + static_cast<unsigned long long>(m)) % b;
            h = h * b + digit;
            f *= b;
            remaining /= b;
        }
        x[i] = static_cast<double>(h) / static_cast<double>(f);
    }
}
