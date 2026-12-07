/**
Halton quasi Monte Carlo sample generator
*/

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Halton.h"

// Definitions of the constants, needed when they are bound to a reference (C++11)
constexpr int Halton::MAXIMUM_DIMENSION;

const unsigned Halton::PRIMES[Halton::MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

Halton::Halton(int dimension): dimension(dimension) {
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("Halton", Logger::FATAL_ERROR, "Halton",
            java::String::format("Dimension %d outside [1, %d]", dimension, MAXIMUM_DIMENSION));
        this->dimension = 1;
    }
}

int
Halton::getDimension() const {
    return dimension;
}

unsigned
Halton::getBase(int i) const {
    return PRIMES[i];
}

/**
The digits are mirrored in integers: h holds the reversed digits and f the
matching power of the base, so the result is the single rounding of h / f.
For any index below 2^32 and the bases used here, h < f < 2^53, so h and f
are exact doubles
*/
double
Halton::getCoordinate(unsigned index, int i) const {
    const unsigned long long base = PRIMES[i];
    unsigned long long h = 0;
    unsigned long long f = 1;
    for ( unsigned long long remaining = index; remaining > 0; remaining /= base ) {
        h = h * base + remaining % base;
        f *= base;
    }
    return static_cast<double>(h) / static_cast<double>(f);
}

void
Halton::getPoint(unsigned index, double x[]) const {
    for ( int i = 0; i < dimension; i++ ) {
        x[i] = getCoordinate(index, i);
    }
}
