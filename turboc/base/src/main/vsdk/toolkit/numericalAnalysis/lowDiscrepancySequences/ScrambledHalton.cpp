/**
Scrambled Halton quasi-Monte Carlo sample sequence
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.h"

const unsigned ScrambledHalton::PRIMES[ScrambledHalton::MAXIMUM_DIMENSION] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

ScrambledHalton::ScrambledHalton(int dimension): dimension(dimension) {
    int i;
    unsigned long largest;

    for ( i = 0; i < MAXIMUM_DIMENSION; i++ ) {
        numberOfDigits[i] = 0;
    }
    if ( dimension < 1 || dimension > MAXIMUM_DIMENSION ) {
        Logger::reportMessage("ScrambledHalton", Logger::FATAL_ERROR, "ScrambledHalton",
            String("Dimension ") + String::valueOf(dimension) + " outside [1, " +
            String::valueOf((int)MAXIMUM_DIMENSION) + "]");
        this->dimension = 1;
    }
    for ( i = 0; i < this->dimension; i++ ) {
        for ( largest = 4294967295UL; largest > 0; largest /= PRIMES[i] ) {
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
and h < f gives a coordinate in [0, 1).

C++ port note: the cpp port keeps h and f in `unsigned long long`; this port
has no 64 bit integer (Turbo C++ 3.0), so it keeps them in doubles, which
hold the same integers exactly (every product and sum is an integer below
2^53), so the quotient is the same double
*/
void
ScrambledHalton::getPoint(unsigned long index, double xRef[]) const {
    int i;
    int m;
    for ( i = 0; i < dimension; i++ ) {
        const unsigned long b = PRIMES[i];
        double h = 0.0;
        double f = 1.0;
        unsigned long remaining = index & 0xFFFFFFFFUL;
        for ( m = 0; m < numberOfDigits[i]; m++ ) {
            // Digit m of the index, zero past its most significant digit,
            // folded with Warnock's shift
            const unsigned long digit = (remaining % b + (unsigned long)m) % b;
            h = h * (double)b + (double)digit;
            f *= (double)b;
            remaining /= b;
        }
        xRef[i] = h / f;
    }
}
