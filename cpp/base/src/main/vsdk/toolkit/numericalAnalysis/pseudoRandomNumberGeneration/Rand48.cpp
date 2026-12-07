/**
POSIX rand48 pseudo-random number generator, bit identical to the GNU C
library
*/

#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

const unsigned long long Rand48::MULTIPLIER = 0x5DEECE66DuLL;
const unsigned long long Rand48::ADDEND = 0xBuLL;
const unsigned long long Rand48::MASK_48 = (1uLL << 48) - 1uLL;
const double Rand48::TWO_TO_48 = 281474976710656.0;

unsigned short Rand48::state[3] = {0, 0, 0};
unsigned short Rand48::previousState[3] = {0, 0, 0};

unsigned long long
Rand48::iterate(unsigned short xsubi[3]) {
    unsigned long long x = (static_cast<unsigned long long>(xsubi[2]) << 32)
        | (static_cast<unsigned long long>(xsubi[1]) << 16)
        | static_cast<unsigned long long>(xsubi[0]);
    x = (MULTIPLIER * x + ADDEND) & MASK_48;
    xsubi[0] = static_cast<unsigned short>(x & 0xFFFFuLL);
    xsubi[1] = static_cast<unsigned short>((x >> 16) & 0xFFFFuLL);
    xsubi[2] = static_cast<unsigned short>((x >> 32) & 0xFFFFuLL);
    return x;
}

/**
glibc builds the double from the 48 state bits directly; x < 2^48 is an exact
double and the division by 2^48 is exact, so both give the same bits
*/
double
Rand48::drand48() {
    return static_cast<double>(iterate(state)) / TWO_TO_48;
}

double
Rand48::erand48(unsigned short xsubi[3]) {
    return static_cast<double>(iterate(xsubi)) / TWO_TO_48;
}

long
Rand48::lrand48() {
    return static_cast<long>(iterate(state) >> 17);
}

void
Rand48::srand48(long seedValue) {
    const unsigned long low32 = static_cast<unsigned long>(seedValue) & 0xFFFFFFFFuL;
    state[0] = 0x330E;
    state[1] = static_cast<unsigned short>(low32 & 0xFFFFuL);
    state[2] = static_cast<unsigned short>((low32 >> 16) & 0xFFFFuL);
}

/**
As glibc, the previous state is saved before seed16v is read
*/
unsigned short *
Rand48::seed48(const unsigned short seed16v[3]) {
    int i;
    for ( i = 0; i < 3; i++ ) {
        previousState[i] = state[i];
    }
    for ( i = 0; i < 3; i++ ) {
        state[i] = seed16v[i];
    }
    return previousState;
}
