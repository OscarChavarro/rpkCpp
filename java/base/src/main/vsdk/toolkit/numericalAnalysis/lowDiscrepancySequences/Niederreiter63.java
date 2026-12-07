//= References:                                                             =
//= [NIED1988] Niederreiter, Harald. "Low-discrepancy and low-dispersion    =
//=     sequences". Journal of Number Theory 30(1), 1988, pp. 51-70.        =
//= [BRAT1992] Bratley, Paul, Fox, Bennett L. and Niederreiter, Harald.     =
//=     "Implementation and tests of low-discrepancy sequences". ACM        =
//=     Transactions on Modeling and Computer Simulation 2(3), 1992, pp.    =
//=     195-213.                                                            =
//=     PDF: doc/references/[BRAT1992]_*.pdf                                =
//= [BRAT1994] Bratley, Paul, Fox, Bennett L. and Niederreiter, Harald.     =
//=     "Algorithm 738: Programs to generate Niederreiter's low-discrepancy =
//=     sequences". ACM Transactions on Mathematical Software 20(4), 1994,  =
//=     pp. 494-495.                                                        =
//=     PDF: doc/references/[BRAT1994]_*.pdf                                =

package vsdk.toolkit.numericalAnalysis.lowDiscrepancySequences;

/**
63-bit 4D base-2 Niederreiter sequence [NIED1988], [BRAT1992], with the
generator matrices of ACM TOMS Algorithm 738 [BRAT1994] (Philippe Bekaert,
RenderPark, Tue Nov 7 2000). Points are 63-bit integers per component: use
toUnitInterval to get coordinates in [0, 1). The first SKIP points are skipped, to
avoid the "initial zeroes" of the sequence.

Immutable: every method computes its result from its arguments.

Port note: the cpp Index (`unsigned long long`) is a long read as unsigned,
and a cpp Point (Index[4]) is a long[] of at least getDimension() = 4
components. The cpp out-parameters (Index *) are one-element long[] holders.
The conversions between unsigned 64-bit integers and doubles reproduce the
cpp static_cast, values of 2^63 and above included.
*/
public final class Niederreiter63
{
    // Dimension of the points
    private static final int DIMEN = 4;

    // Number of bits of a component, the sign bit excluded
    private static final int NBITS = 63;

    // Points skipped at the start of the sequence
    private static final long SKIP = 4096;

    // 2^NBITS (unsigned)
    private static final long NBITS_POW = (1L << NBITS);

    // 2^(NBITS - 1)
    private static final long NBITS_POW1 = (1L << (NBITS - 1));

    // 1 / 2^NBITS: component to [0, 1) coordinate
    private static final double RECIP = 1.0 / 9223372036854775808.0;

    // 2^NBITS: [0, 1) coordinate to component
    private static final double RECIP1 = 9223372036854775808.0;

    // Direction numbers of the generator matrices of [BRAT1994]
    private static final long[][] DIRECTION_NUMBERS = {
        {
            0x4000000000000000L, 0x2000000000000000L, 0x1000000000000000L, 0x0800000000000000L,
            0x0400000000000000L, 0x0200000000000000L, 0x0100000000000000L, 0x0080000000000000L,
            0x0040000000000000L, 0x0020000000000000L, 0x0010000000000000L, 0x0008000000000000L,
            0x0004000000000000L, 0x0002000000000000L, 0x0001000000000000L, 0x0000800000000000L,
            0x0000400000000000L, 0x0000200000000000L, 0x0000100000000000L, 0x0000080000000000L,
            0x0000040000000000L, 0x0000020000000000L, 0x0000010000000000L, 0x0000008000000000L,
            0x0000004000000000L, 0x0000002000000000L, 0x0000001000000000L, 0x0000000800000000L,
            0x0000000400000000L, 0x0000000200000000L, 0x0000000100000000L, 0x0000000080000000L,
            0x0000000040000000L, 0x0000000020000000L, 0x0000000010000000L, 0x0000000008000000L,
            0x0000000004000000L, 0x0000000002000000L, 0x0000000001000000L, 0x0000000000800000L,
            0x0000000000400000L, 0x0000000000200000L, 0x0000000000100000L, 0x0000000000080000L,
            0x0000000000040000L, 0x0000000000020000L, 0x0000000000010000L, 0x0000000000008000L,
            0x0000000000004000L, 0x0000000000002000L, 0x0000000000001000L, 0x0000000000000800L,
            0x0000000000000400L, 0x0000000000000200L, 0x0000000000000100L, 0x0000000000000080L,
            0x0000000000000040L, 0x0000000000000020L, 0x0000000000000010L, 0x0000000000000008L,
            0x0000000000000004L, 0x0000000000000002L, 0x0000000000000001L
        },
        {
            0x4000000000000000L, 0x6000000000000000L, 0x5000000000000000L, 0x7800000000000000L,
            0x4400000000000000L, 0x6600000000000000L, 0x5500000000000000L, 0x7f80000000000000L,
            0x4040000000000000L, 0x6060000000000000L, 0x5050000000000000L, 0x7878000000000000L,
            0x4444000000000000L, 0x6666000000000000L, 0x5555000000000000L, 0x7fff800000000000L,
            0x4000400000000000L, 0x6000600000000000L, 0x5000500000000000L, 0x7800780000000000L,
            0x4400440000000000L, 0x6600660000000000L, 0x5500550000000000L, 0x7f807f8000000000L,
            0x4040404000000000L, 0x6060606000000000L, 0x5050505000000000L, 0x7878787800000000L,
            0x4444444400000000L, 0x6666666600000000L, 0x5555555500000000L, 0x7fffffff80000000L,
            0x4000000040000000L, 0x6000000060000000L, 0x5000000050000000L, 0x7800000078000000L,
            0x4400000044000000L, 0x6600000066000000L, 0x5500000055000000L, 0x7f8000007f800000L,
            0x4040000040400000L, 0x6060000060600000L, 0x5050000050500000L, 0x7878000078780000L,
            0x4444000044440000L, 0x6666000066660000L, 0x5555000055550000L, 0x7fff80007fff8000L,
            0x4000400040004000L, 0x6000600060006000L, 0x5000500050005000L, 0x7800780078007800L,
            0x4400440044004400L, 0x6600660066006600L, 0x5500550055005500L, 0x7f807f807f807f80L,
            0x4040404040404040L, 0x6060606060606060L, 0x5050505050505050L, 0x7878787878787878L,
            0x4444444444444444L, 0x6666666666666666L, 0x5555555555555555L
        },
        {
            0x6000000000000000L, 0x4800000000000000L, 0x3800000000000000L, 0x7a00000000000000L,
            0x5e00000000000000L, 0x3680000000000000L, 0x6580000000000000L, 0x4b20000000000000L,
            0x3e60000000000000L, 0x7ec8000000000000L, 0x5db8000000000000L, 0x315a000000000000L,
            0x603e000000000000L, 0x487e800000000000L, 0x385d800000000000L, 0x7a31200000000000L,
            0x5e60600000000000L, 0x36c8480000000000L, 0x65b8380000000000L, 0x4b5a7a0000000000L,
            0x3e3e5e0000000000L, 0x7efeb68000000000L, 0x5ddde58000000000L, 0x31116b2000000000L,
            0x60005e6000000000L, 0x480036c800000000L, 0x380065b800000000L, 0x7a004b5a00000000L,
            0x5e003e3e00000000L, 0x36807efe80000000L, 0x65805ddd80000000L, 0x4b20311120000000L,
            0x3e60600060000000L, 0x7ec8480048000000L, 0x5db8380038000000L, 0x315a7a007a000000L,
            0x603e5e005e000000L, 0x487eb68036800000L, 0x385de58065800000L, 0x7a316b204b200000L,
            0x5e605e603e600000L, 0x36c836c87ec80000L, 0x65b865b85db80000L, 0x4b5a4b5a315a0000L,
            0x3e3e3e3e603e0000L, 0x7efefefec87e8000L, 0x5dddddddb85d8000L, 0x311111115a312000L,
            0x600000003e606000L, 0x480000007ec84800L, 0x380000005db83800L, 0x7a000000315a7a00L,
            0x5e000000603e5e00L, 0x36800000487eb680L, 0x65800000385de580L, 0x4b2000007a316b20L,
            0x3e6000005e605e60L, 0x7ec8000036c836c8L, 0x5db8000065b865b8L, 0x315a00004b5a4b5aL,
            0x603e00003e3e3e3eL, 0x487e80007efefefeL, 0x385d80005dddddddL
        },
        {
            0x7000000000000000L, 0x6200000000000000L, 0x4600000000000000L, 0x1e00000000000000L,
            0x2c40000000000000L, 0x5ac0000000000000L, 0x37c0000000000000L, 0x7d88000000000000L,
            0x6b58000000000000L, 0x44b8000000000000L, 0x1b31000000000000L, 0x2623000000000000L,
            0x5c47000000000000L, 0x38c6200000000000L, 0x71c4600000000000L, 0x6389e00000000000L,
            0x471ac40000000000L, 0x1e7dac0000000000L, 0x2cf27c0000000000L, 0x5bacd88000000000L,
            0x3719b58000000000L, 0x7c7a6b8000000000L, 0x6af4d31000000000L, 0x45a8823000000000L,
            0x1b58007000000000L, 0x26b8006200000000L, 0x5d31004600000000L, 0x3823001e00000000L,
            0x7007002c40000000L, 0x6206205ac0000000L, 0x46046037c0000000L, 0x1e01e07d88000000L,
            0x2c42c46b58000000L, 0x5ac5ac44b8000000L, 0x37c37c1b31000000L, 0x7d8fd8a623000000L,
            0x6b5eb5dc47000000L, 0x44bc4bb8c6200000L, 0x1b30b361c4600000L, 0x2621625389e00000L,
            0x5c42c4371ac40000L, 0x38c5ac7c7dac0000L, 0x71c37c6af27c0000L, 0x638fd8c5acd88000L,
            0x471eb59b59b58000L, 0x1e7c4ba6ba6b8000L, 0x2cf0b34d34d31000L, 0x5ba9620820823000L,
            0x371ac40000007000L, 0x7c7dac0000006200L, 0x6af27c0000004600L, 0x45acd88000001e00L,
            0x1b59b58000002c40L, 0x26ba6b8000005ac0L, 0x5d34d310000037c0L, 0x3820823000007d88L,
            0x7000007000006b58L, 0x62000062000044b8L, 0x4600004600001b31L, 0x1e00001e00002623L,
            0x2c40002c40005c47L, 0x5ac0005ac00038c6L, 0x37c00037c00071c4L
        }
    };

    private final NiederreiterCore64 core;

    public Niederreiter63()
    {
        core = new NiederreiterCore64(DIRECTION_NUMBERS, NBITS, SKIP, NBITS_POW, NBITS_POW1);
    }

    /** Number of components of a point: 4 */
    public int getDimension()
    {
        return DIMEN;
    }

    /** Number of bits of a component: 63 */
    public int getNumberOfBits()
    {
        return NBITS;
    }

    /** Number of points skipped at the start of the sequence */
    public long getSkip()
    {
        return SKIP;
    }

    /**
    Coordinate of a component (unsigned): component / 2^NBITS, in [0, 1]. A
    double has 53 significant bits, so the components from 2^63 - 512 up give 1.0
    */
    public double toUnitInterval(long component)
    {
        return unsignedToDouble(component) * RECIP;
    }

    /** Component of a coordinate in [0, 1): coordinate * 2^NBITS, truncated */
    public long fromUnitInterval(double coordinate)
    {
        return doubleToUnsigned(coordinate * RECIP1);
    }

    /** Writes the components of the point with the given index (skip excluded) */
    public void getPoint(long index, long[] point)
    {
        core.sample(index, point);
    }

    /**
    Searches the point following (direction > 0) or preceding (direction < 0)
    index[0], that one included, whose first two components lie in the dyadic
    box of the nmsb most significant bits given by msb1 (bit-reversed) and
    rmsb2: see NiederreiterCore64.nextInRange. Returns false, with index[0] and
    point unchanged, when the NBITS-bit index range is exhausted. index is a
    one-element in/out holder
    */
    public boolean getNextPointInRange(
        long[] index,
        int direction,
        int nmsb,
        long msb1,
        long rmsb2,
        long[] point)
    {
        return core.nextInRange(index, direction, nmsb, msb1, rmsb2, point);
    }

    /** NBITS-bit base-2 radical inverse of n */
    public long radicalInverse(long n)
    {
        return core.radicalInverse(n);
    }

    /**
    Folds a point of the unit square onto the standard triangle (0, 0), (1, 0), (0, 1).
    xi1 and xi2 are one-element in/out holders
    */
    public void foldSample(long[] xi1, long[] xi2)
    {
        core.foldSample(xi1, xi2);
    }

    /**
    The cpp static_cast<double>(unsigned long long): the unsigned value of x
    rounded once to the nearest double, ties to even. From 2^63 up (negative
    longs) the value is halved keeping its lowest bit as a sticky bit, which
    rounds the same, and doubled back exactly
    */
    private static double unsignedToDouble(long x)
    {
        if ( x >= 0 ) {
            return (double)x;
        }
        return (double)((x >>> 1) | (x & 1L)) * 2.0;
    }

    /**
    The cpp static_cast<unsigned long long>(double) for values in [0, 2^64),
    truncated toward zero; values from 2^63 up get the top bit set. Outside
    that range cpp is undefined
    */
    private static long doubleToUnsigned(double value)
    {
        if ( value >= RECIP1 ) {
            return (long)(value - RECIP1) ^ Long.MIN_VALUE;
        }
        return (long)value;
    }
}
