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
//= [BEKA1999] Bekaert, Philippe. "Hierarchical and Stochastic Algorithms   =
//=     for Radiosity". PhD thesis, Katholieke Universiteit Leuven, 1999.   =

/*
Shared implementation of the 4D base-2 Niederreiter sequences [NIED1988] of
Niederreiter31 and Niederreiter63, with the generator matrices of [BRAT1994]
given as direction numbers: the point with index n is the xor of the
direction numbers selected by the bits of n + skip. Contrary to [BRAT1992],
the index is not transformed to its Gray code.

The core keeps no state: every method computes its result from its
arguments, so one instance may be shared by any number of threads.
The extensions for hierarchical stochastic radiosity (nextInRange,
foldSample) are Philippe Bekaert's (RenderPark, 1997-2000, see [BEKA1999]).

Port of the cpp template `NiederreiterCore<IndexType, 4, NumberOfBits>`
(NiederreiterCore.txx). TypeScript has no integer types to instantiate it
with, so its two instantiations are written out:
- NiederreiterCore32, IndexType `unsigned` (Niederreiter31): indices and
  components are numbers in [0, 2^32), every result is reduced with `>>> 0`
  so the arithmetic is the cpp 32-bit modular one;
- NiederreiterCore64, IndexType `unsigned long long` (Niederreiter63):
  indices and components are bigints in [0, 2^64), every result that can
  leave the range is reduced with BigInt.asUintN(64, ...).
The cpp out-parameters `IndexType *index`, `IndexType *xi1`, `IndexType *xi2`
are one-element arrays (element 0), and `IndexType point[Dimension]` is an
array of 4 elements the caller gives.
*/

/** NiederreiterCore<unsigned, 4, NumberOfBits>: see the comment at the top of the file */
export class NiederreiterCore32 {
    // Rows of the constant table of direction numbers given to the constructor
    private readonly directionNumbers: readonly (readonly number[])[];
    private readonly numberOfBits: number;
    private readonly skip: number;
    private readonly nBitsPow: number;
    private readonly nBitsPow1: number;

    public constructor(
        directionNumbers: readonly (readonly number[])[],
        numberOfBits: number,
        skip: number,
        nBitsPow: number,
        nBitsPow1: number,
    ) {
        this.directionNumbers = directionNumbers;
        this.numberOfBits = numberOfBits;
        this.skip = skip;
        this.nBitsPow = nBitsPow;
        this.nBitsPow1 = nBitsPow1;
    }

    /**
    Index of the lowest 1 bit of x, x > 0. cpp finds it with a 64-bit de
    Bruijn multiplication; for 32-bit values Math.clz32 of the lowest bit
    gives the same index
    */
    private lowestSetBitIndex(x: number): number {
        return 31 - Math.clz32(x & -x);
    }

    /** Component c of the point with the unskipped index i */
    private component(c: number, i: number): number {
        const row = this.directionNumbers[c]!;
        let value = 0;
        while (i !== 0) {
            value = (value ^ row[this.lowestSetBitIndex(i)]!) >>> 0;
            i = (i & (i - 1)) >>> 0;
        }
        return value;
    }

    public sample(n: number, point: number[]): void {
        const row0 = this.directionNumbers[0]!;
        const row1 = this.directionNumbers[1]!;
        const row2 = this.directionNumbers[2]!;
        const row3 = this.directionNumbers[3]!;
        let i = (n + this.skip) >>> 0;
        let p0 = 0;
        let p1 = 0;
        let p2 = 0;
        let p3 = 0;
        // Visit only the 1 bits of i: lowest set bit, then clear it
        while (i !== 0) {
            const bitIndex = this.lowestSetBitIndex(i);
            p0 ^= row0[bitIndex]!;
            p1 ^= row1[bitIndex]!;
            p2 ^= row2[bitIndex]!;
            p3 ^= row3[bitIndex]!;
            i = (i & (i - 1)) >>> 0;
        }
        point[0] = p0 >>> 0;
        point[1] = p1 >>> 0;
        point[2] = p2 >>> 0;
        point[3] = p3 >>> 0;
    }

    /**
    Finds the next point following (direction > 0) or preceding (direction < 0)
    the point with index index[0], that one included, whose first two components
    lie in the dyadic box given by nmsb, msb1 and rmsb2:
    - component 0 has the same nmsb most significant bits as the base-2 radical
      inverse of msb1 (component 0 is the radical inverse of the index, so this
      fixes the nmsb least significant bits of the index to msb1);
    - component 1 has the same nmsb most significant bits as rmsb2.
    Note the difference between the specification of the two: it makes the
    search cheap. On success index[0] holds the index of the point found, its
    components are written to point and the result is true. The result is false
    when the search runs out of the NumberOfBits-bit index range; then index[0]
    and point are left unchanged
    */
    public nextInRange(
        index: number[],
        direction: number,
        nmsb: number,
        msb1: number,
        rmsb2: number,
        point: number[],
    ): boolean {
        let step = (1 << nmsb) >>> 0;
        const mask = (step - 1) >>> 0;
        const rmask = (mask << (this.numberOfBits - nmsb)) >>> 0;
        msb1 = (msb1 & mask) >>> 0;
        rmsb2 = (rmsb2 & rmask) >>> 0;

        let i = (index[0]! + this.skip) >>> 0;
        if (direction >= 0) {
            i = ((((i & mask) >>> 0 <= msb1 ? i : (i + mask) >>> 0) & ~mask) | msb1) >>> 0;
        } else {
            i = ((((i & mask) >>> 0 >= msb1 ? i : (i - mask) >>> 0) & ~mask) | msb1) >>> 0;
            // Unsigned modular arithmetic: adding step goes down
            step = (0 - step) >>> 0;
        }

        // Component 1 of the candidate i; then only bits from nmsb up change
        const row1 = this.directionNumbers[1]!;
        let c = i;
        let component1 = this.component(1, i);
        let inRange = false;
        while (!inRange) {
            let diff = ((i ^ c) >>> 0) >>> nmsb;
            let bitIndex = nmsb;
            while (diff !== 0) {
                if ((diff & 1) !== 0) {
                    component1 = (component1 ^ row1[bitIndex]!) >>> 0;
                }
                diff >>>= 1;
                bitIndex++;
            }
            c = i;
            i = (i + step) >>> 0;
            if (i >= this.nBitsPow) {
                return false;
            }
            inRange = (component1 & rmask) >>> 0 === rmsb2;
        }

        this.sample((c - this.skip) >>> 0, point);
        index[0] = (c - this.skip) >>> 0;
        return true;
    }

    /**
    The NumberOfBits-bit base-2 radical inverse of n: its bits mirrored
    */
    public radicalInverse(n: number): number {
        n = n >>> 0;
        let inv = 0;
        let f = this.nBitsPow1;
        while (n !== 0) {
            if ((n & 1) !== 0) {
                inv = (inv | f) >>> 0;
            }
            f >>>= 1;
            n >>>= 1;
        }
        return inv;
    }

    /**
    Folds a point of the unit square onto the standard triangle (0, 0), (1, 0),
    (0, 1), keeping the dyadic stratification: at each bit level where both
    coordinates have a 1, the lower bits of both are mirrored. The two least
    significant bits are set to 01 first, so the point is not on a cell boundary
    */
    public foldSample(xi1: number[], xi2: number[]): void {
        let u = xi1[0]! >>> 0;
        let v = xi2[0]! >>> 0;
        let d: number;
        let m: number;

        u = ((u & ~3) | 1) >>> 0;
        v = ((v & ~3) | 1) >>> 0;
        d = (u & v & ~1) >>> 0; // 1s where folding is needed

        m = this.nBitsPow; // Marks most significant bits
        while (d !== 0) {
            if ((d & this.nBitsPow1) !== 0) {
                u = ((u & m) | (~((u - 1) >>> 0) & ~m)) >>> 0;
                v = ((v & m) | (~((v - 1) >>> 0) & ~m)) >>> 0;
            }
            m = (m | (m >>> 1)) >>> 0;
            d = (d << 1) >>> 0;
        }

        xi1[0] = u;
        xi2[0] = v;
    }
}

/** NiederreiterCore<unsigned long long, 4, NumberOfBits>: see the comment at the top of the file */
export class NiederreiterCore64 {
    // Position of the bit b in the top 6 bits of (2^b * 0x03f79d71b4ca8b09), a
    // de Bruijn sequence: the index of the lowest set bit without a loop
    private static readonly DE_BRUIJN_BIT_INDEX: readonly number[] = [
        0, 1, 56, 2, 57, 49, 28, 3, 61, 58, 42, 50, 38, 29, 17, 4, 62, 47, 59, 36, 45, 43, 51, 22, 53, 39, 33, 30, 24,
        18, 12, 5, 63, 55, 48, 27, 60, 41, 37, 16, 46, 35, 44, 21, 52, 32, 23, 11, 54, 26, 40, 15, 34, 20, 31, 10, 25,
        14, 19, 9, 13, 8, 7, 6,
    ];
    private static readonly DE_BRUIJN_SEQUENCE = 0x03f79d71b4ca8b09n;

    // Rows of the constant table of direction numbers given to the constructor
    private readonly directionNumbers: readonly (readonly bigint[])[];
    private readonly numberOfBits: number;
    private readonly skip: bigint;
    private readonly nBitsPow: bigint;
    private readonly nBitsPow1: bigint;

    public constructor(
        directionNumbers: readonly (readonly bigint[])[],
        numberOfBits: number,
        skip: bigint,
        nBitsPow: bigint,
        nBitsPow1: bigint,
    ) {
        this.directionNumbers = directionNumbers;
        this.numberOfBits = numberOfBits;
        this.skip = skip;
        this.nBitsPow = nBitsPow;
        this.nBitsPow1 = nBitsPow1;
    }

    /** Index of the lowest 1 bit of x, x > 0 */
    private lowestSetBitIndex(x: bigint): number {
        return NiederreiterCore64.DE_BRUIJN_BIT_INDEX[
            Number(BigInt.asUintN(64, (x & -x) * NiederreiterCore64.DE_BRUIJN_SEQUENCE) >> 58n)
        ]!;
    }

    /** Component c of the point with the unskipped index i */
    private component(c: number, i: bigint): bigint {
        const row = this.directionNumbers[c]!;
        let value = 0n;
        while (i !== 0n) {
            value ^= row[this.lowestSetBitIndex(i)]!;
            i &= i - 1n;
        }
        return value;
    }

    public sample(n: bigint, point: bigint[]): void {
        const row0 = this.directionNumbers[0]!;
        const row1 = this.directionNumbers[1]!;
        const row2 = this.directionNumbers[2]!;
        const row3 = this.directionNumbers[3]!;
        let i = BigInt.asUintN(64, n + this.skip);
        let p0 = 0n;
        let p1 = 0n;
        let p2 = 0n;
        let p3 = 0n;
        // Visit only the 1 bits of i: lowest set bit, then clear it
        while (i !== 0n) {
            const bitIndex = this.lowestSetBitIndex(i);
            p0 ^= row0[bitIndex]!;
            p1 ^= row1[bitIndex]!;
            p2 ^= row2[bitIndex]!;
            p3 ^= row3[bitIndex]!;
            i &= i - 1n;
        }
        point[0] = p0;
        point[1] = p1;
        point[2] = p2;
        point[3] = p3;
    }

    /** See NiederreiterCore32.nextInRange */
    public nextInRange(
        index: bigint[],
        direction: number,
        nmsb: number,
        msb1: bigint,
        rmsb2: bigint,
        point: bigint[],
    ): boolean {
        let step = BigInt.asUintN(64, 1n << BigInt(nmsb));
        const mask = step - 1n;
        const rmask = BigInt.asUintN(64, mask << BigInt(this.numberOfBits - nmsb));
        const notMask = BigInt.asUintN(64, ~mask);
        msb1 = BigInt.asUintN(64, msb1) & mask;
        rmsb2 = BigInt.asUintN(64, rmsb2) & rmask;

        let i = BigInt.asUintN(64, index[0]! + this.skip);
        if (direction >= 0) {
            i = (((i & mask) <= msb1 ? i : BigInt.asUintN(64, i + mask)) & notMask) | msb1;
        } else {
            i = (((i & mask) >= msb1 ? i : BigInt.asUintN(64, i - mask)) & notMask) | msb1;
            // Unsigned modular arithmetic: adding step goes down
            step = BigInt.asUintN(64, 0n - step);
        }

        // Component 1 of the candidate i; then only bits from nmsb up change
        const row1 = this.directionNumbers[1]!;
        const shift = BigInt(nmsb);
        let c = i;
        let component1 = this.component(1, i);
        let inRange = false;
        while (!inRange) {
            let diff = (i ^ c) >> shift;
            let bitIndex = nmsb;
            while (diff !== 0n) {
                if ((diff & 1n) !== 0n) {
                    component1 ^= row1[bitIndex]!;
                }
                diff >>= 1n;
                bitIndex++;
            }
            c = i;
            i = BigInt.asUintN(64, i + step);
            if (i >= this.nBitsPow) {
                return false;
            }
            inRange = (component1 & rmask) === rmsb2;
        }

        this.sample(BigInt.asUintN(64, c - this.skip), point);
        index[0] = BigInt.asUintN(64, c - this.skip);
        return true;
    }

    /** See NiederreiterCore32.radicalInverse */
    public radicalInverse(n: bigint): bigint {
        n = BigInt.asUintN(64, n);
        let inv = 0n;
        let f = this.nBitsPow1;
        while (n !== 0n) {
            if ((n & 1n) !== 0n) {
                inv |= f;
            }
            f >>= 1n;
            n >>= 1n;
        }
        return inv;
    }

    /** See NiederreiterCore32.foldSample */
    public foldSample(xi1: bigint[], xi2: bigint[]): void {
        let u = BigInt.asUintN(64, xi1[0]!);
        let v = BigInt.asUintN(64, xi2[0]!);
        let d: bigint;
        let m: bigint;

        u = (u & ~3n) | 1n;
        v = (v & ~3n) | 1n;
        d = u & v & ~1n; // 1s where folding is needed

        m = this.nBitsPow; // Marks most significant bits
        while (d !== 0n) {
            if ((d & this.nBitsPow1) !== 0n) {
                u = (u & m) | BigInt.asUintN(64, ~(u - 1n) & ~m);
                v = (v & m) | BigInt.asUintN(64, ~(v - 1n) & ~m);
            }
            m |= m >> 1n;
            d = BigInt.asUintN(64, d << 1n);
        }

        xi1[0] = u;
        xi2[0] = v;
    }
}
