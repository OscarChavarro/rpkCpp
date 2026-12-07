/**
Counter-based pseudo-random sequence with the SplitMix64 output function
*/

#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

SplitMix64Sequence::SplitMix64Sequence(): index(0) {
}

void
SplitMix64Sequence::startSequence(unsigned sequence) {
    index = (static_cast<unsigned long long>(sequence) & 0xFFFFFFFFuLL) << 32;
}

/**
(bits >> 11) is below 2^53, an exact double, and the division by 2^53 is exact
*/
double
SplitMix64Sequence::nextUnitInterval() {
    unsigned long long bits = index++;
    bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9uLL;
    bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EBuLL;
    bits ^= bits >> 31;
    return static_cast<double>(bits >> 11) / 9007199254740992.0;
}
