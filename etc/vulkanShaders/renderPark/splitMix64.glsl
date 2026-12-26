#ifndef RPK_SPLIT_MIX_64_GLSL
#define RPK_SPLIT_MIX_64_GLSL

#include "common/real.glsl"

// VITRAL's SplitMix64Sequence (numericalAnalysis/pseudoRandomNumberGeneration)
// and StratifiedSampling2D (numericalAnalysis/monteCarlo) over it: the
// counter-based sequence of each pixel of the parallel final image of the
// stochastic raytracer. The 64 bit words are uvec2 (low, high), as Vulkan
// does not promise 64 bit integers. In double precision the numbers are those
// of the CPU, bit for bit; in single precision they keep their first 24 bits.

// The counter of the sequence of this invocation
uvec2 splitMixIndex;

// SplitMix64Sequence::startSequence
void splitMixStart(uint sequence)
{
    splitMixIndex = uvec2(0u, sequence);
}

uvec2 splitMixShiftRight(uvec2 word, int bits)
{
    return uvec2((word.x >> bits) | (word.y << (32 - bits)), word.y >> bits);
}

// The low 64 bits of a product
uvec2 splitMixMultiply(uvec2 a, uvec2 b)
{
    uint high;
    uint low;
    umulExtended(a.x, b.x, high, low);
    return uvec2(low, high + a.x * b.y + a.y * b.x);
}

// SplitMix64Sequence::nextUnitInterval: in [0, 1)
real splitMixNext()
{
    uvec2 bits = splitMixIndex;
    splitMixIndex.x += 1u;
    if ( splitMixIndex.x == 0u ) {
        splitMixIndex.y += 1u;
    }
    bits = splitMixMultiply(bits ^ splitMixShiftRight(bits, 30), uvec2(0x1CE4E5B9u, 0xBF58476Du));
    bits = splitMixMultiply(bits ^ splitMixShiftRight(bits, 27), uvec2(0x133111EBu, 0x94D049BBu));
    bits ^= splitMixShiftRight(bits, 31);
#ifdef DOUBLE_PRECISION
    // (bits >> 11) has 53 bits: the sum and the division are exact
    uvec2 top = splitMixShiftRight(bits, 11);
    return (double(top.y) * 4294967296.0LF + double(top.x)) / 9007199254740992.0LF;
#else
    return float(bits.y >> 8) / 16777216.0;
#endif
}

// StratifiedSampling2D::sample for the sample `index` of an object made for
// `divisions.x * divisions.y` samples (StratifiedSampling2D::
// getNumberOfDivisions, computed on the host): stratum `index` while there
// are strata, then uniform
rvec2 stratifiedSample(int index, ivec2 divisions)
{
    if ( index < divisions.x * divisions.y ) {
        int xStratum = index % divisions.x;
        int yStratum = index / divisions.x;
        precise real x1 = (real(xStratum) + splitMixNext()) / real(divisions.x);
        precise real x2 = (real(yStratum) + splitMixNext()) / real(divisions.y);
        return rvec2(x1, x2);
    }
    real x1 = splitMixNext();
    real x2 = splitMixNext();
    return rvec2(x1, x2);
}

#endif
