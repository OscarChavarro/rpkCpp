#ifndef RPK_RAND48_GLSL
#define RPK_RAND48_GLSL

#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

#include "common/real.glsl"

// POSIX erand48 (VITRAL's Rand48), with a jump to any place of a sequence:
// the CPU draws the numbers of all the pixels from one sequence, and each
// invocation starts where the CPU is when it reaches its pixel.

const uint64_t RAND48_MULTIPLIER = 0x5DEECE66DUL;
const uint64_t RAND48_ADDEND = 0xBUL;
const uint64_t RAND48_MASK = 0xFFFFFFFFFFFFUL;

// The state of erand48 from its three 16 bit words
uint64_t rand48State(uint low, uint middle, uint high)
{
    return uint64_t(low) | (uint64_t(middle) << 16) | (uint64_t(high) << 32);
}

// The state after `steps` draws. x -> a x + c composes as an affine map, and
// its powers are taken by squaring (all modulo 2^64, then 2^48)
uint64_t rand48Skip(uint64_t state, uint64_t steps)
{
    uint64_t a = RAND48_MULTIPLIER;
    uint64_t c = RAND48_ADDEND;
    uint64_t totalA = 1UL;
    uint64_t totalC = 0UL;
    while ( steps != 0UL ) {
        if ( (steps & 1UL) != 0UL ) {
            totalA = a * totalA;
            totalC = a * totalC + c;
        }
        c = a * c + c;
        a = a * a;
        steps >>= 1;
    }
    return (totalA * state + totalC) & RAND48_MASK;
}

// Rand48::erand48: the next number of [0, 1). The single precision variant
// keeps it below 1 after the rounding of the conversion.
real rand48Next(inout uint64_t state)
{
    state = (RAND48_MULTIPLIER * state + RAND48_ADDEND) & RAND48_MASK;
#ifdef DOUBLE_PRECISION
    return double(state) / 281474976710656.0LF;
#else
    return min(float(state) / 281474976710656.0, 0.99999994);
#endif
}

#endif
