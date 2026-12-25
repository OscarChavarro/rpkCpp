/**
POSIX rand48 pseudo-random number generator, bit identical to the GNU C
library
*/

#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

const unsigned long Rand48::MULTIPLIER_0 = 0xE66DUL;
const unsigned long Rand48::MULTIPLIER_1 = 0xDEECUL;
const unsigned long Rand48::MULTIPLIER_2 = 0x0005UL;
const unsigned long Rand48::ADDEND = 0xBUL;
const double Rand48::TWO_TO_16 = 65536.0;
const double Rand48::TWO_TO_48 = 281474976710656.0;

unsigned short Rand48::state[3] = {0, 0, 0};
unsigned short Rand48::previousState[3] = {0, 0, 0};

/**
Column 0 is a0 x0 + c, below 2^32. Column 1 adds two products below 2^32 and
the carry, so it is added by 16 bit halves; column 2 is needed only modulo
2^16, where the wrap of `unsigned long` does no harm
*/
void
Rand48::iterate(unsigned short xsubiRef[3]) {
    const unsigned long x0 = (unsigned long)xsubiRef[0];
    const unsigned long x1 = (unsigned long)xsubiRef[1];
    const unsigned long x2 = (unsigned long)xsubiRef[2];
    unsigned long column;
    unsigned long carry;
    unsigned long product0;
    unsigned long product1;
    unsigned long r0;
    unsigned long r1;
    unsigned long r2;

    column = (MULTIPLIER_0 * x0 + ADDEND) & 0xFFFFFFFFUL;
    r0 = column & 0xFFFFUL;
    carry = column >> 16;

    product0 = (MULTIPLIER_0 * x1) & 0xFFFFFFFFUL;
    product1 = (MULTIPLIER_1 * x0) & 0xFFFFFFFFUL;
    column = (product0 & 0xFFFFUL) + (product1 & 0xFFFFUL) + carry;
    r1 = column & 0xFFFFUL;
    carry = (product0 >> 16) + (product1 >> 16) + (column >> 16);

    r2 = (MULTIPLIER_0 * x2 + MULTIPLIER_1 * x1 + MULTIPLIER_2 * x0 + carry) & 0xFFFFUL;

    xsubiRef[0] = (unsigned short)r0;
    xsubiRef[1] = (unsigned short)r1;
    xsubiRef[2] = (unsigned short)r2;
}

/**
glibc builds the double from the 48 state bits directly; the 48-bit value is
an exact double and the division by 2^48 is exact, so both give the same bits
*/
double
Rand48::toUnitInterval(const unsigned short xsubiRef[3]) {
    return (((double)xsubiRef[2] * TWO_TO_16 + (double)xsubiRef[1]) * TWO_TO_16 + (double)xsubiRef[0]) / TWO_TO_48;
}

double
Rand48::drand48() {
    iterate(state);
    return toUnitInterval(state);
}

double
Rand48::erand48(unsigned short xsubiRef[3]) {
    iterate(xsubiRef);
    return toUnitInterval(xsubiRef);
}

long
Rand48::lrand48() {
    iterate(state);
    return (long)state[2] * 32768L + (long)(state[1] >> 1);
}

void
Rand48::srand48(long seedValue) {
    const unsigned long low32 = (unsigned long)seedValue & 0xFFFFFFFFUL;
    state[0] = (unsigned short)0x330E;
    state[1] = (unsigned short)(low32 & 0xFFFFUL);
    state[2] = (unsigned short)((low32 >> 16) & 0xFFFFUL);
}

/**
As glibc, the previous state is saved before seed16v is read
*/
unsigned short *
Rand48::seed48(const unsigned short seed16vRef[3]) {
    int i;
    for ( i = 0; i < 3; i++ ) {
        previousState[i] = state[i];
    }
    for ( i = 0; i < 3; i++ ) {
        state[i] = seed16vRef[i];
    }
    return previousState;
}
