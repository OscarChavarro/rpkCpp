#include <gtest/gtest.h>
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/NiederreiterTestSupport.h"

namespace {

using Index = Niederreiter31::Index;
using Support = NiederreiterTestSupport<Niederreiter31>;

}

TEST(Niederreiter31Test, given_generator_when_getters_then_describeTheSequence) {
    // 1. Arrange and 2. Action
    const Niederreiter31 generator;

    // 3. Assert
    EXPECT_EQ(generator.getDimension(), 4u);
    EXPECT_EQ(generator.getNumberOfBits(), 31u);
    EXPECT_EQ(generator.getSkip(), static_cast<Index>(4096));
    EXPECT_EQ(sizeof(Niederreiter31::Point) / sizeof(Index), 4u);
}

// Components are NBITS-bit fractions: component / 2^NBITS and back
TEST(Niederreiter31Test, given_components_when_convertedToUnitIntervalAndBack_then_exact) {
    // 1. Arrange
    const Niederreiter31 generator;
    const Index one = 1;
    const Index top = (one << 31) - 1;

    // 2. Action and 3. Assert
    EXPECT_EQ(generator.toUnitInterval(0), 0.0);
    EXPECT_EQ(generator.toUnitInterval(one << (31 - 1)), 0.5);
    EXPECT_LT(generator.toUnitInterval(top), 1.0);
    EXPECT_EQ(generator.fromUnitInterval(0.5), one << (31 - 1));
    EXPECT_EQ(generator.fromUnitInterval(0.25), one << (31 - 2));
    // Any 31-bit component is an exact double
    for ( Index n = 0; n < 100000; n++ ) {
        const Index component = (n * 2654435761u) >> 1;
        ASSERT_EQ(generator.fromUnitInterval(generator.toUnitInterval(component)), component);
    }
}

TEST(Niederreiter31Test, given_anyIndex_when_radicalInverse_then_bitsMirrored) {
    // 1. Arrange
    const Niederreiter31 generator;

    for ( Index n = 0; n < 100000; n++ ) {
        // 2. Action
        const Index value = (n * 2654435761u) & (Support::rangeSize(generator) - 1);

        // 3. Assert
        ASSERT_EQ(generator.radicalInverse(value), Support::mirroredBits(value, generator.getNumberOfBits())) << "value " << value;
    }
    EXPECT_EQ(generator.radicalInverse(0), static_cast<Index>(0));
    EXPECT_EQ(generator.radicalInverse(1), Support::rangeSize(generator) >> 1);
    EXPECT_EQ(generator.radicalInverse(Support::rangeSize(generator) - 1), Support::rangeSize(generator) - 1);
}

// The generator matrix of the first component is the identity [BRAT1992]:
// component 0 is the radical inverse of the unskipped index
TEST(Niederreiter31Test, given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse) {
    // 1. Arrange
    const Niederreiter31 generator;
    Niederreiter31::Point point;

    for ( Index n = 0; n < 100000; n++ ) {
        // 2. Action
        generator.getPoint(n, point);

        // 3. Assert
        ASSERT_EQ(point[0], Support::mirroredBits(n + generator.getSkip(), generator.getNumberOfBits())) << "index " << n;
    }
}

TEST(Niederreiter31Test, given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkComponentStratification(generator);
}

TEST(Niederreiter31Test, given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkRangeSearch(generator);
}

// Finding C19: the old static search corrupted its state on overflow and
// returned nullptr; now it fails without side effects
TEST(Niederreiter31Test, given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkOverflow(generator);
}

TEST(Niederreiter31Test, given_pointsOfUnitSquare_when_folded_then_inStandardTriangle) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkFolding(generator, 2654435761u, 40503u * 69069u);
}

TEST(Niederreiter31Test, given_anyIndex_when_samePointRequestedTwice_then_identical) {
    // 1. Arrange
    const Niederreiter31 generator;
    Niederreiter31::Point first;
    Niederreiter31::Point other;
    Niederreiter31::Point again;
    generator.getPoint(123456, first);

    // 2. Action
    generator.getPoint(7, other);
    generator.getPoint(123456, again);

    // 3. Assert
    for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
        EXPECT_EQ(again[c], first[c]);
    }
}

/**
Hash of points, radical inverses and folded samples, from the static
implementation before the immutable redesign (plan step 1c)
*/
TEST(Niederreiter31Test, given_pointsRadicalInversesAndFolds_when_hashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Niederreiter31 generator;
    CharacterizationHash hash;
    Niederreiter31::Point point;

    // 2. Action
    for ( Index n = 0; n < 300000; n++ ) {
        generator.getPoint(n, point);
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            hash.addUnsigned(point[c]);
        }
    }
    for ( Index n = 2147483647u - 4096u - 1000u; n < 2147483647u - 4096u; n++ ) {
        generator.getPoint(n, point);
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            hash.addUnsigned(point[c]);
        }
    }
    for ( Index n = 0; n < 100000; n++ ) {
        hash.addUnsigned(generator.radicalInverse(n * 2654435761u));
    }
    for ( Index n = 0; n < 100000; n++ ) {
        Index a = n * 2654435761u >> 1;
        Index b = n * 40503u * 69069u >> 1;
        generator.foldSample(&a, &b);
        hash.addUnsigned(a);
        hash.addUnsigned(b);
    }

    // 3. Assert
    EXPECT_EQ(hash.getHash(), 0x7cb28b14cc270190uLL);
}

/**
Hash of 40 consecutive range searches up and down, for the boxes of up to
8 bits, from the static implementation before the immutable redesign
*/
TEST(Niederreiter31Test, given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Niederreiter31 generator;
    CharacterizationHash hash;

    // 2. Action
    for ( int nmsb = 0; nmsb <= 8; nmsb++ ) {
        for ( Index cell = 0; cell < (static_cast<Index>(1) << (2 * nmsb)) && cell < 64; cell++ ) {
            const Index msb1 = cell & ((static_cast<Index>(1) << nmsb) - 1);
            const Index rmsb2 = nmsb ? ((cell >> nmsb) << (generator.getNumberOfBits() - nmsb)) : 0;
            for ( int direction = -1; direction <= 1; direction += 2 ) {
                Index index = direction > 0 ? 0 : (1u << 28);
                for ( int k = 0; k < 40; k++ ) {
                    Niederreiter31::Point point;
                    if ( !generator.getNextPointInRange(&index, direction, nmsb, msb1, rmsb2, point) ) {
                        hash.addUnsigned(0xDEAD);
                        break;
                    }
                    hash.addUnsigned(index);
                    for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
                        hash.addUnsigned(point[c]);
                    }
                    index += direction;
                }
            }
        }
    }

    // 3. Assert
    EXPECT_EQ(hash.getHash(), 0x64217cb759b1f958uLL);
}
