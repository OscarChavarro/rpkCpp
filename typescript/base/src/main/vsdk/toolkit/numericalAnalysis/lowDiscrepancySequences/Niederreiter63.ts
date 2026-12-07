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

import { NiederreiterCore64 } from "./NiederreiterCore.js";

/**
63-bit 4D base-2 Niederreiter sequence [NIED1988], [BRAT1992], with the
generator matrices of ACM TOMS Algorithm 738 [BRAT1994] (Philippe Bekaert,
RenderPark, Tue Nov 7 2000). Points are 63-bit integers per component: use
toUnitInterval to get coordinates in [0, 1). The first SKIP points are skipped, to
avoid the "initial zeroes" of the sequence.

Immutable: every method computes its result from its arguments.

Port of cpp `Niederreiter63`. The cpp `Index` (`unsigned long long`) is a
bigint in [0, 2^64): arguments are reduced with BigInt.asUintN(64, ...) and
the arithmetic is the cpp 64-bit modular one (see NiederreiterCore64). The
cpp out-parameters `Index *index`, `Index *xi1` and `Index *xi2` are
one-element arrays (element 0); a `Point` is a 4-element array the caller
gives.
*/
export class Niederreiter63 {
    // Dimension of the points
    private static readonly DIMEN = 4;

    // Number of bits of a component, the sign bit excluded
    private static readonly NBITS = 63;

    // Points skipped at the start of the sequence
    private static readonly SKIP = 4096n;

    // 2^NBITS
    private static readonly NBITS_POW = 1n << 63n;

    // 2^(NBITS - 1)
    private static readonly NBITS_POW1 = 1n << 62n;

    // 1 / 2^NBITS: component to [0, 1) coordinate
    private static readonly RECIP = 1.0 / 9223372036854775808.0;

    // 2^NBITS: [0, 1) coordinate to component
    private static readonly RECIP1 = 9223372036854775808.0;

    // Direction numbers of the generator matrices of [BRAT1994]
    private static readonly DIRECTION_NUMBERS: readonly (readonly bigint[])[] = [
        [
            0x4000000000000000n,
            0x2000000000000000n,
            0x1000000000000000n,
            0x0800000000000000n,
            0x0400000000000000n,
            0x0200000000000000n,
            0x0100000000000000n,
            0x0080000000000000n,
            0x0040000000000000n,
            0x0020000000000000n,
            0x0010000000000000n,
            0x0008000000000000n,
            0x0004000000000000n,
            0x0002000000000000n,
            0x0001000000000000n,
            0x0000800000000000n,
            0x0000400000000000n,
            0x0000200000000000n,
            0x0000100000000000n,
            0x0000080000000000n,
            0x0000040000000000n,
            0x0000020000000000n,
            0x0000010000000000n,
            0x0000008000000000n,
            0x0000004000000000n,
            0x0000002000000000n,
            0x0000001000000000n,
            0x0000000800000000n,
            0x0000000400000000n,
            0x0000000200000000n,
            0x0000000100000000n,
            0x0000000080000000n,
            0x0000000040000000n,
            0x0000000020000000n,
            0x0000000010000000n,
            0x0000000008000000n,
            0x0000000004000000n,
            0x0000000002000000n,
            0x0000000001000000n,
            0x0000000000800000n,
            0x0000000000400000n,
            0x0000000000200000n,
            0x0000000000100000n,
            0x0000000000080000n,
            0x0000000000040000n,
            0x0000000000020000n,
            0x0000000000010000n,
            0x0000000000008000n,
            0x0000000000004000n,
            0x0000000000002000n,
            0x0000000000001000n,
            0x0000000000000800n,
            0x0000000000000400n,
            0x0000000000000200n,
            0x0000000000000100n,
            0x0000000000000080n,
            0x0000000000000040n,
            0x0000000000000020n,
            0x0000000000000010n,
            0x0000000000000008n,
            0x0000000000000004n,
            0x0000000000000002n,
            0x0000000000000001n,
        ],
        [
            0x4000000000000000n,
            0x6000000000000000n,
            0x5000000000000000n,
            0x7800000000000000n,
            0x4400000000000000n,
            0x6600000000000000n,
            0x5500000000000000n,
            0x7f80000000000000n,
            0x4040000000000000n,
            0x6060000000000000n,
            0x5050000000000000n,
            0x7878000000000000n,
            0x4444000000000000n,
            0x6666000000000000n,
            0x5555000000000000n,
            0x7fff800000000000n,
            0x4000400000000000n,
            0x6000600000000000n,
            0x5000500000000000n,
            0x7800780000000000n,
            0x4400440000000000n,
            0x6600660000000000n,
            0x5500550000000000n,
            0x7f807f8000000000n,
            0x4040404000000000n,
            0x6060606000000000n,
            0x5050505000000000n,
            0x7878787800000000n,
            0x4444444400000000n,
            0x6666666600000000n,
            0x5555555500000000n,
            0x7fffffff80000000n,
            0x4000000040000000n,
            0x6000000060000000n,
            0x5000000050000000n,
            0x7800000078000000n,
            0x4400000044000000n,
            0x6600000066000000n,
            0x5500000055000000n,
            0x7f8000007f800000n,
            0x4040000040400000n,
            0x6060000060600000n,
            0x5050000050500000n,
            0x7878000078780000n,
            0x4444000044440000n,
            0x6666000066660000n,
            0x5555000055550000n,
            0x7fff80007fff8000n,
            0x4000400040004000n,
            0x6000600060006000n,
            0x5000500050005000n,
            0x7800780078007800n,
            0x4400440044004400n,
            0x6600660066006600n,
            0x5500550055005500n,
            0x7f807f807f807f80n,
            0x4040404040404040n,
            0x6060606060606060n,
            0x5050505050505050n,
            0x7878787878787878n,
            0x4444444444444444n,
            0x6666666666666666n,
            0x5555555555555555n,
        ],
        [
            0x6000000000000000n,
            0x4800000000000000n,
            0x3800000000000000n,
            0x7a00000000000000n,
            0x5e00000000000000n,
            0x3680000000000000n,
            0x6580000000000000n,
            0x4b20000000000000n,
            0x3e60000000000000n,
            0x7ec8000000000000n,
            0x5db8000000000000n,
            0x315a000000000000n,
            0x603e000000000000n,
            0x487e800000000000n,
            0x385d800000000000n,
            0x7a31200000000000n,
            0x5e60600000000000n,
            0x36c8480000000000n,
            0x65b8380000000000n,
            0x4b5a7a0000000000n,
            0x3e3e5e0000000000n,
            0x7efeb68000000000n,
            0x5ddde58000000000n,
            0x31116b2000000000n,
            0x60005e6000000000n,
            0x480036c800000000n,
            0x380065b800000000n,
            0x7a004b5a00000000n,
            0x5e003e3e00000000n,
            0x36807efe80000000n,
            0x65805ddd80000000n,
            0x4b20311120000000n,
            0x3e60600060000000n,
            0x7ec8480048000000n,
            0x5db8380038000000n,
            0x315a7a007a000000n,
            0x603e5e005e000000n,
            0x487eb68036800000n,
            0x385de58065800000n,
            0x7a316b204b200000n,
            0x5e605e603e600000n,
            0x36c836c87ec80000n,
            0x65b865b85db80000n,
            0x4b5a4b5a315a0000n,
            0x3e3e3e3e603e0000n,
            0x7efefefec87e8000n,
            0x5dddddddb85d8000n,
            0x311111115a312000n,
            0x600000003e606000n,
            0x480000007ec84800n,
            0x380000005db83800n,
            0x7a000000315a7a00n,
            0x5e000000603e5e00n,
            0x36800000487eb680n,
            0x65800000385de580n,
            0x4b2000007a316b20n,
            0x3e6000005e605e60n,
            0x7ec8000036c836c8n,
            0x5db8000065b865b8n,
            0x315a00004b5a4b5an,
            0x603e00003e3e3e3en,
            0x487e80007efefefen,
            0x385d80005dddddddn,
        ],
        [
            0x7000000000000000n,
            0x6200000000000000n,
            0x4600000000000000n,
            0x1e00000000000000n,
            0x2c40000000000000n,
            0x5ac0000000000000n,
            0x37c0000000000000n,
            0x7d88000000000000n,
            0x6b58000000000000n,
            0x44b8000000000000n,
            0x1b31000000000000n,
            0x2623000000000000n,
            0x5c47000000000000n,
            0x38c6200000000000n,
            0x71c4600000000000n,
            0x6389e00000000000n,
            0x471ac40000000000n,
            0x1e7dac0000000000n,
            0x2cf27c0000000000n,
            0x5bacd88000000000n,
            0x3719b58000000000n,
            0x7c7a6b8000000000n,
            0x6af4d31000000000n,
            0x45a8823000000000n,
            0x1b58007000000000n,
            0x26b8006200000000n,
            0x5d31004600000000n,
            0x3823001e00000000n,
            0x7007002c40000000n,
            0x6206205ac0000000n,
            0x46046037c0000000n,
            0x1e01e07d88000000n,
            0x2c42c46b58000000n,
            0x5ac5ac44b8000000n,
            0x37c37c1b31000000n,
            0x7d8fd8a623000000n,
            0x6b5eb5dc47000000n,
            0x44bc4bb8c6200000n,
            0x1b30b361c4600000n,
            0x2621625389e00000n,
            0x5c42c4371ac40000n,
            0x38c5ac7c7dac0000n,
            0x71c37c6af27c0000n,
            0x638fd8c5acd88000n,
            0x471eb59b59b58000n,
            0x1e7c4ba6ba6b8000n,
            0x2cf0b34d34d31000n,
            0x5ba9620820823000n,
            0x371ac40000007000n,
            0x7c7dac0000006200n,
            0x6af27c0000004600n,
            0x45acd88000001e00n,
            0x1b59b58000002c40n,
            0x26ba6b8000005ac0n,
            0x5d34d310000037c0n,
            0x3820823000007d88n,
            0x7000007000006b58n,
            0x62000062000044b8n,
            0x4600004600001b31n,
            0x1e00001e00002623n,
            0x2c40002c40005c47n,
            0x5ac0005ac00038c6n,
            0x37c00037c00071c4n,
        ],
    ];

    private readonly core: NiederreiterCore64;

    public constructor() {
        this.core = new NiederreiterCore64(
            Niederreiter63.DIRECTION_NUMBERS,
            Niederreiter63.NBITS,
            Niederreiter63.SKIP,
            Niederreiter63.NBITS_POW,
            Niederreiter63.NBITS_POW1,
        );
    }

    /** Number of components of a point: 4 */
    public getDimension(): number {
        return Niederreiter63.DIMEN;
    }

    /** Number of bits of a component: 63 */
    public getNumberOfBits(): number {
        return Niederreiter63.NBITS;
    }

    /** Number of points skipped at the start of the sequence */
    public getSkip(): Niederreiter63.Index {
        return Niederreiter63.SKIP;
    }

    /**
    Coordinate of a component: component / 2^NBITS, in [0, 1]. A double has 53
    significant bits, so the components from 2^63 - 512 up give 1.0. Number()
    of a bigint rounds to nearest, ties to even, as cpp
    `static_cast<double>(unsigned long long)`
    */
    public toUnitInterval(component: Niederreiter63.Index): number {
        return Number(BigInt.asUintN(64, component)) * Niederreiter63.RECIP;
    }

    /**
    Component of a coordinate in [0, 1): coordinate * 2^NBITS, truncated (cpp
    `static_cast<Index>`, defined for products in [0, 2^64))
    */
    public fromUnitInterval(coordinate: number): Niederreiter63.Index {
        return BigInt.asUintN(64, BigInt(Math.trunc(coordinate * Niederreiter63.RECIP1)));
    }

    /** Writes the components of the point with the given index (skip excluded) */
    public getPoint(index: Niederreiter63.Index, point: Niederreiter63.Point): void {
        this.core.sample(BigInt.asUintN(64, index), point);
    }

    /**
    Searches the point following (direction > 0) or preceding (direction < 0)
    index[0], that one included, whose first two components lie in the dyadic
    box of the nmsb most significant bits given by msb1 (bit-reversed) and
    rmsb2: see NiederreiterCore32.nextInRange. Returns false, with index[0] and
    point unchanged, when the NBITS-bit index range is exhausted
    */
    public getNextPointInRange(
        index: Niederreiter63.Index[],
        direction: number,
        nmsb: number,
        msb1: Niederreiter63.Index,
        rmsb2: Niederreiter63.Index,
        point: Niederreiter63.Point,
    ): boolean {
        return this.core.nextInRange(index, direction, nmsb, msb1, rmsb2, point);
    }

    /** NBITS-bit base-2 radical inverse of n */
    public radicalInverse(n: Niederreiter63.Index): Niederreiter63.Index {
        return this.core.radicalInverse(n);
    }

    /** Folds a point of the unit square onto the standard triangle (0, 0), (1, 0), (0, 1) */
    public foldSample(xi1: Niederreiter63.Index[], xi2: Niederreiter63.Index[]): void {
        this.core.foldSample(xi1, xi2);
    }
}

/** cpp member types `Niederreiter63::Index` and `Niederreiter63::Point` */
export namespace Niederreiter63 {
    /** cpp `unsigned long long`: an integer in [0, 2^64) */
    export type Index = bigint;

    /** cpp `Index[DIMEN]`: the DIMEN = 4 components of a point, NBITS-bit integers */
    export type Point = [Index, Index, Index, Index];
}
