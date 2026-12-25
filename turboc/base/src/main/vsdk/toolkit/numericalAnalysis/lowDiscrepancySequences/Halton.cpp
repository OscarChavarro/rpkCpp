/**
Halton quasi Monte Carlo sample generator
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Halton.h"

const unsigned Halton::PRIMES[Halton::MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

Halton::Halton(int dimension): dimension(dimension) {
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("Halton", Logger::FATAL_ERROR, "Halton",
            String("Dimension ") + String::valueOf(dimension) + " outside [1, " +
            String::valueOf((int)MAXIMUM_DIMENSION) + "]");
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
are exact doubles.

C++ port note: the cpp port keeps h and f in `unsigned long long`; this port
has no 64 bit integer (Turbo C++ 3.0), so it keeps them in doubles, which
hold the same integers exactly (every product and sum is an integer below
2^53), so the quotient is the same double
*/
double
Halton::getCoordinate(unsigned long index, int i) const {
    const unsigned long base = PRIMES[i];
    double h = 0.0;
    double f = 1.0;
    unsigned long remaining;
    for ( remaining = index & 0xFFFFFFFFUL; remaining > 0; remaining /= base ) {
        h = h * (double)base + (double)(remaining % base);
        f *= (double)base;
    }
    return h / f;
}

void
Halton::getPoint(unsigned long index, double xRef[]) const {
    int i;
    for ( i = 0; i < dimension; i++ ) {
        xRef[i] = getCoordinate(index, i);
    }
}
