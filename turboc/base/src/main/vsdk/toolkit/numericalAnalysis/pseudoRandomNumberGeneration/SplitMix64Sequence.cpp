/**
Counter-based pseudo-random sequence with the SplitMix64 output function
*/

#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

SplitMix64Sequence::SplitMix64Sequence(): high(0UL), low(0UL) {
}

void
SplitMix64Sequence::startSequence(unsigned long sequence) {
    high = sequence & 0xFFFFFFFFUL;
    low = 0UL;
}

/**
The low word of low * constantLow comes from four products of 16 bit pieces
(each below 2^32); the high word adds their high parts and the cross products
low * constantHigh and high * constantLow, all modulo 2^32
*/
void
SplitMix64Sequence::multiply(unsigned long *highRef, unsigned long *lowRef,
    unsigned long constantHigh, unsigned long constantLow) {
    const unsigned long a0 = *lowRef & 0xFFFFUL;
    const unsigned long a1 = (*lowRef >> 16) & 0xFFFFUL;
    const unsigned long b0 = constantLow & 0xFFFFUL;
    const unsigned long b1 = (constantLow >> 16) & 0xFFFFUL;
    const unsigned long p00 = a0 * b0;
    const unsigned long p01 = a0 * b1;
    const unsigned long p10 = a1 * b0;
    const unsigned long p11 = a1 * b1;
    const unsigned long middle = (p00 >> 16) + (p01 & 0xFFFFUL) + (p10 & 0xFFFFUL);
    const unsigned long productLow = (((middle & 0xFFFFUL) << 16) | (p00 & 0xFFFFUL)) & 0xFFFFFFFFUL;
    const unsigned long productHigh = (p11 + (p01 >> 16) + (p10 >> 16) + (middle >> 16)) & 0xFFFFFFFFUL;
    *highRef = (productHigh + ((*lowRef * constantHigh) & 0xFFFFFFFFUL) +
        ((*highRef * constantLow) & 0xFFFFFFFFUL)) & 0xFFFFFFFFUL;
    *lowRef = productLow;
}

/**
(bits >> 11) is below 2^53: its 21 high and 32 low bits give an exact double,
and the division by 2^53 is exact
*/
double
SplitMix64Sequence::nextUnitInterval() {
    unsigned long bitsHigh = high;
    unsigned long bitsLow = low;
    unsigned long top;
    unsigned long bottom;

    low = (low + 1UL) & 0xFFFFFFFFUL;
    if ( low == 0UL ) {
        high = (high + 1UL) & 0xFFFFFFFFUL;
    }

    // bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9
    bitsLow = (bitsLow ^ ((bitsLow >> 30) | (bitsHigh << 2))) & 0xFFFFFFFFUL;
    bitsHigh = (bitsHigh ^ (bitsHigh >> 30)) & 0xFFFFFFFFUL;
    multiply(&bitsHigh, &bitsLow, 0xBF58476DUL, 0x1CE4E5B9UL);

    // bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EB
    bitsLow = (bitsLow ^ ((bitsLow >> 27) | (bitsHigh << 5))) & 0xFFFFFFFFUL;
    bitsHigh = (bitsHigh ^ (bitsHigh >> 27)) & 0xFFFFFFFFUL;
    multiply(&bitsHigh, &bitsLow, 0x94D049BBUL, 0x133111EBUL);

    // bits ^= bits >> 31
    bitsLow = (bitsLow ^ ((bitsLow >> 31) | (bitsHigh << 1))) & 0xFFFFFFFFUL;
    bitsHigh = (bitsHigh ^ (bitsHigh >> 31)) & 0xFFFFFFFFUL;

    top = bitsHigh >> 11;
    bottom = ((bitsLow >> 11) | (bitsHigh << 21)) & 0xFFFFFFFFUL;
    return ((double)top * 4294967296.0 + (double)bottom) / 9007199254740992.0;
}
