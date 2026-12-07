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

import { NiederreiterCore32 } from "./NiederreiterCore.js";

/**
31-bit 4D base-2 Niederreiter sequence [NIED1988], [BRAT1992], with the
generator matrices of ACM TOMS Algorithm 738 [BRAT1994] (Philippe Bekaert,
RenderPark, Thu Oct 23 1997). Points are 31-bit integers per component: use
toUnitInterval to get coordinates in [0, 1). The first SKIP points are skipped, to
avoid the "initial zeroes" of the sequence.

Immutable: every method computes its result from its arguments.

Port of cpp `Niederreiter31`. The cpp `Index` (`unsigned`) is a number in
[0, 2^32): arguments are reduced with `>>> 0` and the arithmetic is the cpp
32-bit modular one (see NiederreiterCore32). The cpp out-parameters
`Index *index`, `Index *xi1` and `Index *xi2` are one-element arrays
(element 0); a `Point` is a 4-element array the caller gives.
*/
export class Niederreiter31 {
    // Dimension of the points
    private static readonly DIMEN = 4;

    // Number of bits of a component, the sign bit excluded
    private static readonly NBITS = 31;

    // Points skipped at the start of the sequence
    private static readonly SKIP = 4096;

    // 2^NBITS
    private static readonly NBITS_POW = 2147483648;

    // 2^(NBITS - 1)
    private static readonly NBITS_POW1 = 1073741824;

    // 1 / 2^NBITS: component to [0, 1) coordinate
    private static readonly RECIP = 1.0 / 2147483648.0;

    // 2^NBITS: [0, 1) coordinate to component
    private static readonly RECIP1 = 2147483648.0;

    // Direction numbers of the generator matrices of [BRAT1994]
    private static readonly DIRECTION_NUMBERS: readonly (readonly number[])[] = [
        [
            0x40000000, 0x20000000, 0x10000000, 0x08000000, 0x04000000, 0x02000000, 0x01000000, 0x00800000, 0x00400000,
            0x00200000, 0x00100000, 0x00080000, 0x00040000, 0x00020000, 0x00010000, 0x00008000, 0x00004000, 0x00002000,
            0x00001000, 0x00000800, 0x00000400, 0x00000200, 0x00000100, 0x00000080, 0x00000040, 0x00000020, 0x00000010,
            0x00000008, 0x00000004, 0x00000002, 0x00000001,
        ],
        [
            0x40000000, 0x60000000, 0x50000000, 0x78000000, 0x44000000, 0x66000000, 0x55000000, 0x7f800000, 0x40400000,
            0x60600000, 0x50500000, 0x78780000, 0x44440000, 0x66660000, 0x55550000, 0x7fff8000, 0x40004000, 0x60006000,
            0x50005000, 0x78007800, 0x44004400, 0x66006600, 0x55005500, 0x7f807f80, 0x40404040, 0x60606060, 0x50505050,
            0x78787878, 0x44444444, 0x66666666, 0x55555555,
        ],
        [
            0x60000000, 0x48000000, 0x38000000, 0x7a000000, 0x5e000000, 0x36800000, 0x65800000, 0x4b200000, 0x3e600000,
            0x7ec80000, 0x5db80000, 0x315a0000, 0x603e0000, 0x487e8000, 0x385d8000, 0x7a312000, 0x5e606000, 0x36c84800,
            0x65b83800, 0x4b5a7a00, 0x3e3e5e00, 0x7efeb680, 0x5ddde580, 0x31116b20, 0x60005e60, 0x480036c8, 0x380065b8,
            0x7a004b5a, 0x5e003e3e, 0x36807efe, 0x65805ddd,
        ],
        [
            0x70000000, 0x62000000, 0x46000000, 0x1e000000, 0x2c400000, 0x5ac00000, 0x37c00000, 0x7d880000, 0x6b580000,
            0x44b80000, 0x1b310000, 0x26230000, 0x5c470000, 0x38c62000, 0x71c46000, 0x6389e000, 0x471ac400, 0x1e7dac00,
            0x2cf27c00, 0x5bacd880, 0x3719b580, 0x7c7a6b80, 0x6af4d310, 0x45a88230, 0x1b580070, 0x26b80062, 0x5d310046,
            0x3823001e, 0x7007002c, 0x6206205a, 0x46046037,
        ],
    ];

    private readonly core: NiederreiterCore32;

    public constructor() {
        this.core = new NiederreiterCore32(
            Niederreiter31.DIRECTION_NUMBERS,
            Niederreiter31.NBITS,
            Niederreiter31.SKIP,
            Niederreiter31.NBITS_POW,
            Niederreiter31.NBITS_POW1,
        );
    }

    /** Number of components of a point: 4 */
    public getDimension(): number {
        return Niederreiter31.DIMEN;
    }

    /** Number of bits of a component: 31 */
    public getNumberOfBits(): number {
        return Niederreiter31.NBITS;
    }

    /** Number of points skipped at the start of the sequence */
    public getSkip(): Niederreiter31.Index {
        return Niederreiter31.SKIP;
    }

    /** Coordinate in [0, 1) of a component: component / 2^NBITS */
    public toUnitInterval(component: Niederreiter31.Index): number {
        return (component >>> 0) * Niederreiter31.RECIP;
    }

    /**
    Component of a coordinate in [0, 1): coordinate * 2^NBITS, truncated (cpp
    `static_cast<Index>`, defined for products in [0, 2^32))
    */
    public fromUnitInterval(coordinate: number): Niederreiter31.Index {
        return Math.trunc(coordinate * Niederreiter31.RECIP1) >>> 0;
    }

    /** Writes the components of the point with the given index (skip excluded) */
    public getPoint(index: Niederreiter31.Index, point: Niederreiter31.Point): void {
        this.core.sample(index >>> 0, point);
    }

    /**
    Searches the point following (direction > 0) or preceding (direction < 0)
    index[0], that one included, whose first two components lie in the dyadic
    box of the nmsb most significant bits given by msb1 (bit-reversed) and
    rmsb2: see NiederreiterCore32.nextInRange. Returns false, with index[0] and
    point unchanged, when the NBITS-bit index range is exhausted
    */
    public getNextPointInRange(
        index: Niederreiter31.Index[],
        direction: number,
        nmsb: number,
        msb1: Niederreiter31.Index,
        rmsb2: Niederreiter31.Index,
        point: Niederreiter31.Point,
    ): boolean {
        return this.core.nextInRange(index, direction, nmsb, msb1 >>> 0, rmsb2 >>> 0, point);
    }

    /** NBITS-bit base-2 radical inverse of n */
    public radicalInverse(n: Niederreiter31.Index): Niederreiter31.Index {
        return this.core.radicalInverse(n);
    }

    /** Folds a point of the unit square onto the standard triangle (0, 0), (1, 0), (0, 1) */
    public foldSample(xi1: Niederreiter31.Index[], xi2: Niederreiter31.Index[]): void {
        this.core.foldSample(xi1, xi2);
    }
}

/** cpp member types `Niederreiter31::Index` and `Niederreiter31::Point` */
export namespace Niederreiter31 {
    /** cpp `unsigned`: an integer in [0, 2^32) */
    export type Index = number;

    /** cpp `Index[DIMEN]`: the DIMEN = 4 components of a point, NBITS-bit integers */
    export type Point = [Index, Index, Index, Index];
}
