//= References:                                                             =
//= [STEE2014] Steele, Guy L., Lea, Doug and Flood, Christine H. "Fast       =
//=     splittable pseudorandom number generators". ACM SIGPLAN Notices      =
//=     49(10) (OOPSLA 2014), 2014, pp. 453-472.                             =
//= [STAF2011] Stafford, David. "Better bit mixing: improving on            =
//=     MurmurHash3's 64-bit finalizer". Web article, 2011 (variant Mix13).  =

/**
Counter-based pseudo-random sequence: value k is the output function of
SplitMix64 [STEE2014], Stafford's 64-bit mixer Mix13 [STAF2011], applied to
the 64-bit index i + k, with its 53 most significant bits divided by 2^53, so
it lies in [0, 1). Unlike the SplitMix64 generator, the index grows by one,
not by the golden gamma: the mixer alone spreads consecutive indices.

startSequence(s) sets the index to s * 2^32, so each of the 2^32 sequences has
2^32 values of its own. A computation that gives every work item (a pixel,
for example) its own sequence gets the same numbers whatever the order or the
thread in which the items run.

Port note: the cpp `unsigned long long` index is held as two unsigned 32-bit
halves, and the mixer is computed on them with exact 32-bit arithmetic, giving
the same bits as the cpp code.
*/
export class SplitMix64Sequence {
    private high = 0;
    private low = 0;

    /** Index sequence * 2^32: the first value of sequence (an unsigned 32-bit value) */
    public startSequence(sequence: number): void {
        this.high = sequence >>> 0;
        this.low = 0;
    }

    /** Value of the current index, in [0, 1); then the index grows by one */
    public nextUnitInterval(): number {
        let high = this.high;
        let low = this.low;
        this.low = (low + 1) >>> 0;
        if (this.low === 0) {
            this.high = (high + 1) >>> 0;
        }

        // bits = (bits ^ (bits >> 30)) * 0xBF58476D1CE4E5B9
        low = (low ^ ((low >>> 30) | (high << 2))) >>> 0;
        high = (high ^ (high >>> 30)) >>> 0;
        let productHigh = SplitMix64Sequence.multiplyHigh(low, 0x1ce4e5b9, high, 0xbf58476d);
        let productLow = Math.imul(low, 0x1ce4e5b9) >>> 0;
        high = productHigh;
        low = productLow;

        // bits = (bits ^ (bits >> 27)) * 0x94D049BB133111EB
        low = (low ^ ((low >>> 27) | (high << 5))) >>> 0;
        high = (high ^ (high >>> 27)) >>> 0;
        productHigh = SplitMix64Sequence.multiplyHigh(low, 0x133111eb, high, 0x94d049bb);
        productLow = Math.imul(low, 0x133111eb) >>> 0;
        high = productHigh;
        low = productLow;

        // bits ^= bits >> 31
        low = (low ^ ((low >>> 31) | (high << 1))) >>> 0;
        high = (high ^ (high >>> 31)) >>> 0;

        // (bits >> 11) / 2^53: an integer below 2^53, exact as a double
        const top = high >>> 11;
        const bottom = ((low >>> 11) | (high << 21)) >>> 0;
        return (top * 4294967296 + bottom) / 9007199254740992;
    }

    /**
    Upper half of the 64-bit product (high:low) * (constantHigh:constantLow),
    modulo 2^64
    */
    private static multiplyHigh(low: number, constantLow: number, high: number, constantHigh: number): number {
        return (
            (SplitMix64Sequence.multiplyHigh32(low, constantLow) +
                Math.imul(low, constantHigh) +
                Math.imul(high, constantLow)) >>>
            0
        );
    }

    /** Upper 32 bits of the 64-bit product of two unsigned 32-bit integers */
    private static multiplyHigh32(a: number, b: number): number {
        const a0 = a & 0xffff;
        const a1 = a >>> 16;
        const b0 = b & 0xffff;
        const b1 = b >>> 16;
        const p00 = a0 * b0;
        const p01 = a0 * b1;
        const p10 = a1 * b0;
        const middle = (p00 >>> 16) + (p01 & 0xffff) + (p10 & 0xffff);
        return (a1 * b1 + Math.floor(p01 / 65536) + Math.floor(p10 / 65536) + Math.floor(middle / 65536)) >>> 0;
    }
}
