//= References:                                                             =
//= [FAUR1982] Faure, Henri. "Discrepance de suites associees a un systeme  =
//=     de numeration (en dimension s)". Acta Arithmetica 41(4), 1982, pp.  =
//=     337-351.                                                            =
//= [TEZU1995] Tezuka, Shu. "Uniform Random Numbers: Theory and Practice".  =
//=     Kluwer, 1995, pp. 179-180 (generalized Faure sequences).            =
//= [FOX1986] Fox, Bennett L. "Algorithm 647: Implementation and Relative   =
//=     Efficiency of Quasirandom Sequence Generators". ACM Transactions on =
//=     Mathematical Software 12(4), 1986, pp. 362-376.                     =
//=     PDF: doc/references/[FOX1986]_*.pdf                                 =

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";
import { FaureVariant } from "./FaureVariant.js";

/**
Faure low-discrepancy sequences [FAUR1982] and generalized Faure sequences
[TEZU1995]: (0, s)-sequences in the prime base p, the first prime p >= s
[FOX1986]. Coordinate i of point n has the base-p digits y = C_i a mod p,
where a are the base-p digits of n and C_i is the generator matrix of the
coordinate:
- original: C_i[j][k] = binomial(k, j) i^(k - j) mod p (the i-th power of the
  transposed Pascal matrix),
- generalized: C_i = P^i (P^i)^T mod p, with P the lower triangular Pascal matrix.
As in [FOX1986], the first p^4 points are skipped: getPoint(seed) is the point
with index seed + p^4.

Port of cpp `Faure`. Every cpp `int` value stays below 2^31 and every product
below p^2, so numbers are exact; the cpp integer divisions are Math.trunc.
The cpp matrix `generatorMatrix[MAXIMUM_DIMENSION][MAXIMUM_DIGITS][MAXIMUM_DIGITS]`
is one Int32Array in row-major order.
*/
export class Faure {
    private static readonly MAXIMUM_DIMENSION = 10;
    // Number of base-2 digits of MAXIMUM_INDEX, the most any supported base needs
    private static readonly MAXIMUM_DIGITS = 31;
    // Largest index, seed + getSkip() + 1, of a generated point
    private static readonly MAXIMUM_INDEX = 2147483647;

    // Base of dimension s: the first prime p >= s [FOX1986] (2 for s = 1)
    private static readonly BASE: readonly number[] = [2, 2, 3, 5, 5, 7, 7, 11, 11, 11];

    private readonly dimension: number;
    private readonly variant: FaureVariant;
    private readonly base: number;
    private readonly skip: number;
    private readonly numberOfDigits: number;
    private readonly generatorMatrix: Int32Array = new Int32Array(
        Faure.MAXIMUM_DIMENSION * Faure.MAXIMUM_DIGITS * Faure.MAXIMUM_DIGITS,
    );

    /** Dimension in [1, 10]; outside it, a fatal error */
    public constructor(dimension: number, variant: FaureVariant) {
        this.dimension = dimension;
        this.variant = variant;
        if (dimension < 1 || dimension > Faure.MAXIMUM_DIMENSION) {
            Logger.reportMessage(
                "Faure",
                Logger.FATAL_ERROR,
                "Faure",
                JavaString.format("Dimension %d outside [1, %d]", dimension, Faure.MAXIMUM_DIMENSION).toString(),
            );
            this.dimension = 1;
        }
        this.base = Faure.BASE[this.dimension - 1]!;

        // Base-p digits of MAXIMUM_INDEX: enough for every index seed + skip + 1
        let numberOfDigits = 0;
        for (let remaining = Faure.MAXIMUM_INDEX; remaining > 0; remaining = Math.trunc(remaining / this.base)) {
            numberOfDigits++;
        }
        this.numberOfDigits = numberOfDigits;

        // [FOX1986]: drop the first p^4 points
        this.skip = this.base * this.base * this.base * this.base - 1;

        if (variant === FaureVariant.GENERALIZED) {
            this.setGeneralizedGeneratorMatrices();
        } else {
            this.setOriginalGeneratorMatrices();
        }
    }

    public getDimension(): number {
        return this.dimension;
    }

    public getVariant(): FaureVariant {
        return this.variant;
    }

    public getBase(): number {
        return this.base;
    }

    public getSkip(): number {
        return this.skip;
    }

    public getMaximumSeed(): number {
        return Faure.MAXIMUM_INDEX - this.skip - 1;
    }

    /** Offset of generatorMatrix[i][j][k] */
    private static entry(i: number, j: number, k: number): number {
        return (i * Faure.MAXIMUM_DIGITS + j) * Faure.MAXIMUM_DIGITS + k;
    }

    /**
    Original Faure generator matrices [FAUR1982]:
    generatorMatrix[i][j][k] = binomial(k, j) i^(k - j) mod p for k >= j, else 0
    */
    private setOriginalGeneratorMatrices(): void {
        const binomial = new Int32Array(Faure.MAXIMUM_DIGITS * Faure.MAXIMUM_DIGITS);
        const D = Faure.MAXIMUM_DIGITS;

        // binomial[k][j] = C(k, j) mod p (Pascal's triangle)
        for (let k = 0; k < this.numberOfDigits; k++) {
            binomial[k * D] = 1;
            for (let j = 1; j <= k; j++) {
                binomial[k * D + j] = (binomial[(k - 1) * D + j - 1]! + binomial[(k - 1) * D + j]!) % this.base;
            }
        }

        for (let i = 0; i < this.dimension; i++) {
            for (let j = 0; j < this.numberOfDigits; j++) {
                for (let k = 0; k < this.numberOfDigits; k++) {
                    if (k >= j) {
                        this.generatorMatrix[Faure.entry(i, j, k)] =
                            (binomial[k * D + j]! * this.powerModulo(i, k - j, this.base)) % this.base;
                    } else {
                        this.generatorMatrix[Faure.entry(i, j, k)] = 0;
                    }
                }
            }
        }
    }

    /**
    Generalized Faure generator matrices [TEZU1995, pp. 179-180]:
    generatorMatrix[i] = P^i (P^i)^T mod p, that is
    generatorMatrix[i][m][n] = sum over q <= min(m, n) of C(m, q) C(n, q) i^(m + n - 2q) mod p
    */
    private setGeneralizedGeneratorMatrices(): void {
        const P = new Int32Array(Faure.MAXIMUM_DIGITS * Faure.MAXIMUM_DIGITS);
        const D = Faure.MAXIMUM_DIGITS;

        // Lower triangular Pascal matrix mod p
        for (let j = 0; j < this.numberOfDigits; j++) {
            P[j * D] = 1;
            for (let k = 1; k <= j; k++) {
                P[j * D + k] = (P[(j - 1) * D + k - 1]! + P[(j - 1) * D + k]!) % this.base;
            }
        }

        for (let i = 0; i < this.dimension; i++) {
            for (let m = 0; m < this.numberOfDigits; m++) {
                for (let n = 0; n < this.numberOfDigits; n++) {
                    const Q = m < n ? m : n;
                    let sum = 0;
                    for (let q = 0; q <= Q; q++) {
                        const term = (P[m * D + q]! * P[n * D + q]!) % this.base;
                        sum = (sum + term * this.powerModulo(i, m + n - 2 * q, this.base)) % this.base;
                    }
                    this.generatorMatrix[Faure.entry(i, m, n)] = sum;
                }
            }
        }
    }

    /**
    Writes the getDimension() coordinates of point seed + getSkip() + 1 into x.

    Coordinates are computed directly from the digits of the index, so any seed
    in [0, getMaximumSeed()] can be requested in any order
    */
    public getPoint(seed: number, x: number[]): void {
        if (seed < 0 || seed > this.getMaximumSeed()) {
            Logger.reportMessage(
                "Faure",
                Logger.FATAL_ERROR,
                "getPoint",
                JavaString.format("Seed %d outside [0, %d]", seed, this.getMaximumSeed()).toString(),
            );
            return;
        }

        const digit = new Int32Array(Faure.MAXIMUM_DIGITS);
        let remaining = seed + this.skip + 1;
        for (let k = 0; k < this.numberOfDigits; k++) {
            digit[k] = remaining % this.base;
            remaining = Math.trunc(remaining / this.base);
        }

        for (let i = 0; i < this.dimension; i++) {
            let xx = 0;
            for (let j = this.numberOfDigits - 1; j >= 0; j--) {
                let y = 0;
                for (let k = 0; k < this.numberOfDigits; k++) {
                    y = (y + this.generatorMatrix[Faure.entry(i, j, k)]! * digit[k]!) % this.base;
                }
                xx = xx / this.base + y;
            }
            x[i] = xx / this.base;
        }
    }

    /**
    value^exponent mod modulus in integers, with 0^0 = 1. Every intermediate
    value is below modulus^2, so it cannot overflow for the bases used here
    */
    private powerModulo(value: number, exponent: number, modulus: number): number {
        let result = 1 % modulus;
        const reducedValue = value % modulus;
        for (let e = 0; e < exponent; e++) {
            result = (result * reducedValue) % modulus;
        }
        return result;
    }
}
