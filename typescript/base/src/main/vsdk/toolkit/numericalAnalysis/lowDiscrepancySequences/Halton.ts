//= References:                                                             =
//= [CORP1935a] van der Corput, Johannes G. "Verteilungsfunktionen (Erste   =
//=     Mitteilung)". Proceedings of the Koninklijke Akademie van           =
//=     Wetenschappen te Amsterdam 38, 1935, pp. 813-821.                   =
//=     PDF: doc/references/[CORP1935a]_*.pdf                               =
//= [HALT1960] Halton, John H. "On the efficiency of certain quasi-random   =
//=     sequences of points in evaluating multi-dimensional integrals".     =
//=     Numerische Mathematik 2(1), 1960, pp. 84-90.                        =
//=     PDF: doc/references/[HALT1960]_*.pdf                                =
//= [HALT1964] Halton, John H. and Smith, G. B. "Algorithm 247:             =
//=     Radical-inverse quasi-random point sequence". Communications of the =
//=     ACM 7(12), 1964, pp. 701-702.                                       =
//=     PDF: doc/references/[HALT1964]_*.pdf                                =

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";

/**
Halton low-discrepancy sequence [HALT1960]: coordinate i of point n is the
radical inverse of n in the i-th prime base (2, 3, 5, ...), that is the base-b
digits of n mirrored around the radix point [HALT1964]. In base 2 it is the
van der Corput sequence [CORP1935a]. There is no skip: point 0 is the origin.

Port of cpp `Halton`. The cpp `unsigned` index is taken modulo 2^32
(`index >>> 0`); the cpp `unsigned long long` digit arithmetic stays below
2^53, so it is exact with numbers. The cpp output array `x[]` is an array
the caller gives.
*/
export class Halton {
    // Largest dimension: one prime base per coordinate
    private static readonly MAXIMUM_DIMENSION = 10;

    // Base of each coordinate: the first MAXIMUM_DIMENSION primes
    private static readonly PRIMES: readonly number[] = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29];

    private readonly dimension: number;

    /** Dimension in [1, 10]; outside it, a fatal error */
    public constructor(dimension: number) {
        this.dimension = dimension;
        if (dimension < 1 || dimension > Halton.MAXIMUM_DIMENSION) {
            Logger.reportMessage(
                "Halton",
                Logger.FATAL_ERROR,
                "Halton",
                JavaString.format("Dimension %d outside [1, %d]", dimension, Halton.MAXIMUM_DIMENSION).toString(),
            );
            this.dimension = 1;
        }
    }

    public getDimension(): number {
        return this.dimension;
    }

    /** Base of coordinate i */
    public getBase(i: number): number {
        return Halton.PRIMES[i]!;
    }

    /**
    Radical inverse of index in the base of coordinate i.

    The digits are mirrored in integers: h holds the reversed digits and f the
    matching power of the base, so the result is the single rounding of h / f.
    For any index below 2^32 and the bases used here, h < f < 2^53, so h and f
    are exact doubles
    */
    public getCoordinate(index: number, i: number): number {
        const base = Halton.PRIMES[i]!;
        let h = 0;
        let f = 1;
        for (let remaining = index >>> 0; remaining > 0; remaining = Math.floor(remaining / base)) {
            h = h * base + (remaining % base);
            f *= base;
        }
        return h / f;
    }

    /** Writes the getDimension() coordinates of point index into x */
    public getPoint(index: number, x: number[]): void {
        for (let i = 0; i < this.dimension; i++) {
            x[i] = this.getCoordinate(index, i);
        }
    }
}
