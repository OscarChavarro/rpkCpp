#ifndef __NIEDERREITER_TEST_SUPPORT__
#define __NIEDERREITER_TEST_SUPPORT__

#include <gtest/gtest.h>
#include <vector>

/**
Checks shared by the tests of Niederreiter31 and Niederreiter63, written
from the definitions of [NIED1988], [BRAT1992] and the dyadic boxes of
NiederreiterCore::nextInRange, independently of the generator code
*/
template<typename Generator>
class NiederreiterTestSupport {
  public:
    using Index = typename Generator::Index;

    /** numberOfBits-bit radical inverse: bit k of n goes to bit numberOfBits - 1 - k */
    static Index mirroredBits(Index n, unsigned numberOfBits) {
        Index result = 0;
        for ( unsigned k = 0; k < numberOfBits; k++ ) {
            if ( (n >> k) & 1 ) {
                result |= static_cast<Index>(1) << (numberOfBits - 1 - k);
            }
        }
        return result;
    }

    /** 2^numberOfBits */
    static Index rangeSize(const Generator &generator) {
        return static_cast<Index>(1) << generator.getNumberOfBits();
    }

    /**
    True when the first two components lie in the dyadic box of
    getNextPointInRange: the nmsb most significant bits of component 0 are
    those of the radical inverse of msb1, and those of component 1 are rmsb2
    */
    static bool inBox(const Index point[], unsigned numberOfBits, int nmsb, Index msb1, Index rmsb2) {
        if ( nmsb == 0 ) {
            return true;
        }
        const unsigned shift = numberOfBits - static_cast<unsigned>(nmsb);
        const Index mask = (static_cast<Index>(1) << nmsb) - 1;
        return (point[0] >> shift) == (mirroredBits(msb1 & mask, numberOfBits) >> shift) && (point[1] >> shift) == (rmsb2 >> shift);
    }

    /**
    For every box of up to nmsb = 4 bits and several start indices, in both
    directions: the point found lies in the box, equals getPoint of the index
    returned, and no index between the start and it has a point in the box
    */
    static void checkRangeSearch(const Generator &generator) {
        const unsigned bits = generator.getNumberOfBits();
        for ( int nmsb = 0; nmsb <= 4; nmsb++ ) {
            const Index cells = static_cast<Index>(1) << (2 * nmsb);
            for ( Index cell = 0; cell < cells; cell += 1 + cells / 16 ) {
                const Index msb1 = cell & ((static_cast<Index>(1) << nmsb) - 1);
                const Index rmsb2 = nmsb ? (cell >> nmsb) << (bits - nmsb) : 0;
                for ( Index start = 5000; start < 200000; start += 48611 ) {
                    for ( int direction = -1; direction <= 1; direction += 2 ) {
                        Index index = start;
                        typename Generator::Point point;
                        ASSERT_TRUE(generator.getNextPointInRange(&index, direction, nmsb, msb1, rmsb2, point));
                        ASSERT_TRUE(inBox(point, bits, nmsb, msb1, rmsb2)) << "nmsb " << nmsb << " cell " << cell;
                        typename Generator::Point expected;
                        generator.getPoint(index, expected);
                        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
                            ASSERT_EQ(point[c], expected[c]);
                        }
                        const Index first = direction > 0 ? start : index + 1;
                        const Index last = direction > 0 ? index : start + 1;
                        if ( direction > 0 ) {
                            ASSERT_GE(index, start);
                        } else {
                            ASSERT_LE(index, start);
                        }
                        for ( Index skipped = first; skipped < last; skipped++ ) {
                            typename Generator::Point other;
                            generator.getPoint(skipped, other);
                            ASSERT_FALSE(inBox(other, bits, nmsb, msb1, rmsb2))
                                << "index " << skipped << " in the box was skipped, nmsb " << nmsb << " cell " << cell
                                << " start " << start << " direction " << direction;
                        }
                    }
                }
            }
        }
    }

    /** Each component alone: an aligned block of 2^k points has one point in each of 2^k cells */
    static void checkComponentStratification(const Generator &generator) {
        const unsigned k = 10;
        const Index n = static_cast<Index>(1) << k;
        // The skip is a multiple of n, so index 0 starts an aligned block
        ASSERT_EQ(generator.getSkip() % n, static_cast<Index>(0));
        for ( unsigned c = 0; c < generator.getDimension(); c++ ) {
            std::vector<int> hits(n, 0);
            for ( Index index = 0; index < n; index++ ) {
                typename Generator::Point point;
                generator.getPoint(index, point);
                hits[point[c] >> (generator.getNumberOfBits() - k)]++;
            }
            for ( Index cell = 0; cell < n; cell++ ) {
                ASSERT_EQ(hits[cell], 1) << "component " << c << " cell " << cell;
            }
        }
    }

    /**
    The folded point lies in the standard triangle (u + v <= 2^NBITS) and
    its bit 0 is 1, so it is not on a cell boundary (folding mirrors the
    lower bits, which turns the 01 set first into 11); points whose
    coordinates have no common 1 bit above bit 0 are already in the triangle
    and keep their coordinates, with the two lowest bits set to 01
    */
    static void checkFolding(const Generator &generator, Index multiplier1, Index multiplier2) {
        const Index size = rangeSize(generator);
        for ( Index n = 0; n < 100000; n++ ) {
            Index u = (n * multiplier1) & (size - 1);
            Index v = (n * multiplier2) & (size - 1);
            const Index u01 = (u & ~static_cast<Index>(3)) | 1;
            const Index v01 = (v & ~static_cast<Index>(3)) | 1;
            const bool alreadyInside = ((u01 & v01) & ~static_cast<Index>(1)) == 0;
            generator.foldSample(&u, &v);
            ASSERT_EQ(u & 1, static_cast<Index>(1));
            ASSERT_EQ(v & 1, static_cast<Index>(1));
            ASSERT_LE(static_cast<unsigned long long>(u) + static_cast<unsigned long long>(v),
                      static_cast<unsigned long long>(size)) << "n " << n;
            if ( alreadyInside ) {
                ASSERT_EQ(u, u01);
                ASSERT_EQ(v, v01);
            }
        }
    }

    /**
    Past the end of the index range the search fails and leaves index and
    point as they were: upwards from the last index, downwards from index 0
    through a box with no point among the indices below
    */
    static void checkOverflow(const Generator &generator) {
        typename Generator::Point point = {11, 22, 33, 44};
        const Index last = rangeSize(generator) - generator.getSkip() - 2;
        Index index = last;
        EXPECT_FALSE(generator.getNextPointInRange(&index, +1, 1, 0, 0, point));
        EXPECT_EQ(index, last);
        EXPECT_EQ(point[0], static_cast<Index>(11));
        EXPECT_EQ(point[3], static_cast<Index>(44));

        bool failed = false;
        for ( Index cell = 0; cell < 256 && !failed; cell++ ) {
            const Index rmsb2 = cell << (generator.getNumberOfBits() - 8);
            index = 0;
            if ( !generator.getNextPointInRange(&index, -1, 8, 0, rmsb2, point) ) {
                failed = true;
                EXPECT_EQ(index, static_cast<Index>(0));
                EXPECT_EQ(point[1], static_cast<Index>(22));
            }
        }
        EXPECT_TRUE(failed);
    }
};

#endif
