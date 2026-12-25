#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"

const Niederreiter31::Index Niederreiter31::NBITS_POW = ((Niederreiter31::Index)1) << Niederreiter31::NBITS;
const Niederreiter31::Index Niederreiter31::NBITS_POW1 = ((Niederreiter31::Index)1) << (Niederreiter31::NBITS - 1);
const double Niederreiter31::RECIP = 1.0 / 2147483648.0;
const double Niederreiter31::RECIP1 = 2147483648.0;

const Niederreiter31::Index Niederreiter31::DIRECTION_NUMBERS[Niederreiter31::DIMEN][Niederreiter31::NBITS] = {
    {
        0x40000000UL, 0x20000000UL, 0x10000000UL, 0x08000000UL,
        0x04000000UL, 0x02000000UL, 0x01000000UL, 0x00800000UL,
        0x00400000UL, 0x00200000UL, 0x00100000UL, 0x00080000UL,
        0x00040000UL, 0x00020000UL, 0x00010000UL, 0x00008000UL,
        0x00004000UL, 0x00002000UL, 0x00001000UL, 0x00000800UL,
        0x00000400UL, 0x00000200UL, 0x00000100UL, 0x00000080UL,
        0x00000040UL, 0x00000020UL, 0x00000010UL, 0x00000008UL,
        0x00000004UL, 0x00000002UL, 0x00000001UL
    },
    {
        0x40000000UL, 0x60000000UL, 0x50000000UL, 0x78000000UL,
        0x44000000UL, 0x66000000UL, 0x55000000UL, 0x7f800000UL,
        0x40400000UL, 0x60600000UL, 0x50500000UL, 0x78780000UL,
        0x44440000UL, 0x66660000UL, 0x55550000UL, 0x7fff8000UL,
        0x40004000UL, 0x60006000UL, 0x50005000UL, 0x78007800UL,
        0x44004400UL, 0x66006600UL, 0x55005500UL, 0x7f807f80UL,
        0x40404040UL, 0x60606060UL, 0x50505050UL, 0x78787878UL,
        0x44444444UL, 0x66666666UL, 0x55555555UL
    },
    {
        0x60000000UL, 0x48000000UL, 0x38000000UL, 0x7a000000UL,
        0x5e000000UL, 0x36800000UL, 0x65800000UL, 0x4b200000UL,
        0x3e600000UL, 0x7ec80000UL, 0x5db80000UL, 0x315a0000UL,
        0x603e0000UL, 0x487e8000UL, 0x385d8000UL, 0x7a312000UL,
        0x5e606000UL, 0x36c84800UL, 0x65b83800UL, 0x4b5a7a00UL,
        0x3e3e5e00UL, 0x7efeb680UL, 0x5ddde580UL, 0x31116b20UL,
        0x60005e60UL, 0x480036c8UL, 0x380065b8UL, 0x7a004b5aUL,
        0x5e003e3eUL, 0x36807efeUL, 0x65805dddUL
    },
    {
        0x70000000UL, 0x62000000UL, 0x46000000UL, 0x1e000000UL,
        0x2c400000UL, 0x5ac00000UL, 0x37c00000UL, 0x7d880000UL,
        0x6b580000UL, 0x44b80000UL, 0x1b310000UL, 0x26230000UL,
        0x5c470000UL, 0x38c62000UL, 0x71c46000UL, 0x6389e000UL,
        0x471ac400UL, 0x1e7dac00UL, 0x2cf27c00UL, 0x5bacd880UL,
        0x3719b580UL, 0x7c7a6b80UL, 0x6af4d310UL, 0x45a88230UL,
        0x1b580070UL, 0x26b80062UL, 0x5d310046UL, 0x3823001eUL,
        0x7007002cUL, 0x6206205aUL, 0x46046037UL
    }
};

Niederreiter31::Niederreiter31(): core(&DIRECTION_NUMBERS[0][0], NBITS, SKIP, NBITS_POW, NBITS_POW1) {
}

unsigned
Niederreiter31::getDimension() const {
    return DIMEN;
}

unsigned
Niederreiter31::getNumberOfBits() const {
    return NBITS;
}

Niederreiter31::Index
Niederreiter31::getSkip() const {
    return SKIP;
}

double
Niederreiter31::toUnitInterval(Index component) const {
    return (double)(component & 0xFFFFFFFFUL) * RECIP;
}

Niederreiter31::Index
Niederreiter31::fromUnitInterval(double coordinate) const {
    return ((Index)(coordinate * RECIP1)) & 0xFFFFFFFFUL;
}

void
Niederreiter31::getPoint(Index index, Point point) const {
    core.sample(index, point);
}

BOOLEAN
Niederreiter31::getNextPointInRange(
    Index *indexRef,
    int direction,
    int nmsb,
    Index msb1,
    Index rmsb2,
    Point point) const
{
    return core.nextInRange(indexRef, direction, nmsb, msb1, rmsb2, point);
}

Niederreiter31::Index
Niederreiter31::radicalInverse(Index n) const {
    return core.radicalInverse(n);
}

void
Niederreiter31::foldSample(Index *xi1Ref, Index *xi2Ref) const {
    core.foldSample(xi1Ref, xi2Ref);
}
