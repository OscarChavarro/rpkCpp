//= References:                                                             =
//= [HALT1960] Halton, John H. "On the efficiency of certain quasi-random   =
//=     sequences of points in evaluating multi-dimensional integrals".     =
//=     Numerische Mathematik 2(1), 1960, pp. 84-90.                        =
//=     PDF: doc/references/[HALT1960]_*.pdf                                =
//= [KOCI1997] Kocis, Ladislav and Whiten, William J. "Computational        =
//=     investigations of low-discrepancy sequences". ACM Transactions on   =
//=     Mathematical Software 23(2), 1997, pp. 266-294.                     =
//=     PDF: doc/references/[KOCI1997]_*.pdf                                =

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";

/**
Scrambled (folded) Halton sequence: a generalized Halton sequence [HALT1960],
[KOCI1997] in which digit m of the index in base b, a_m, is replaced by
(a_m + m) mod b before the digits are mirrored about the radix point. The
folding is applied to a fixed number K of digits, those of the largest index
2^32 - 1 in base b, leading zeros of the index included: for each position
it is a permutation of the digits, so the first b^k points still fall one in
each interval [c b^-k, (c + 1) b^-k) of each coordinate (the
folding used to stop at the last nonzero digit of the index, so indices like
0 and 2 in base 2 gave the same point). The comment of the original code
attributes the folding to Warnock. Coordinate i uses the i-th prime base.
There is no skip.

Port of cpp `ScrambledHalton`. The cpp `unsigned` index is taken modulo 2^32
(`index >>> 0`); the cpp `unsigned long long` digit arithmetic stays below
2^53, so it is exact with numbers.
*/
export class ScrambledHalton {
    // Largest dimension: one prime base per coordinate
    private static readonly MAXIMUM_DIMENSION = 10;

    // Base of each coordinate: the first MAXIMUM_DIMENSION primes
    private static readonly PRIMES: readonly number[] = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29];

    private readonly dimension: number;

    // K for each coordinate: number of digits of 2^32 - 1 in its base
    private readonly numberOfDigits: Int32Array = new Int32Array(ScrambledHalton.MAXIMUM_DIMENSION);

    /** Dimension in [1, 10]; outside it, a fatal error */
    public constructor(dimension: number) {
        this.dimension = dimension;
        if (dimension < 1 || dimension > ScrambledHalton.MAXIMUM_DIMENSION) {
            Logger.reportMessage(
                "ScrambledHalton",
                Logger.FATAL_ERROR,
                "ScrambledHalton",
                JavaString.format(
                    "Dimension %d outside [1, %d]",
                    dimension,
                    ScrambledHalton.MAXIMUM_DIMENSION,
                ).toString(),
            );
            this.dimension = 1;
        }
        for (let i = 0; i < this.dimension; i++) {
            const base = ScrambledHalton.PRIMES[i]!;
            for (let largest = 4294967295; largest > 0; largest = Math.floor(largest / base)) {
                this.numberOfDigits[i]!++;
            }
        }
    }

    public getDimension(): number {
        return this.dimension;
    }

    /**
    Writes the getDimension() coordinates of point index into x.

    The folded digits are mirrored in integers: h holds them reversed and f is
    b^K, so each coordinate is the single rounding of h / f. With K digits of
    2^32 - 1, f = b^K < 2^35 for every base used, so h and f are exact doubles
    and h < f gives a coordinate in [0, 1)
    */
    public getPoint(index: number, x: number[]): void {
        for (let i = 0; i < this.dimension; i++) {
            const b = ScrambledHalton.PRIMES[i]!;
            let h = 0;
            let f = 1;
            let remaining = index >>> 0;
            for (let m = 0; m < this.numberOfDigits[i]!; m++) {
                // Digit m of the index, zero past its most significant digit,
                // folded with Warnock's shift
                const digit = ((remaining % b) + m) % b;
                h = h * b + digit;
                f *= b;
                remaining = Math.floor(remaining / b);
            }
            x[i] = h / f;
        }
    }
}
