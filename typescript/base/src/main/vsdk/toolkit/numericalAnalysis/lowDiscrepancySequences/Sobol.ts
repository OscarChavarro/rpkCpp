//= References:                                                             =
//= [SOBO1967] Sobol', Ilya M. "On the distribution of points in a cube and =
//=     the approximate evaluation of integrals". USSR Computational        =
//=     Mathematics and Mathematical Physics 7(4), 1967, pp. 86-112.        =
//= [ANTO1979] Antonov, I. A. and Saleev, V. M. "An economic method of      =
//=     computing LP-tau-sequences". USSR Computational Mathematics and     =
//=     Mathematical Physics 19(1), 1979, pp. 252-256.                      =
//= [BRAT1988] Bratley, Paul and Fox, Bennett L. "Algorithm 659:            =
//=     Implementing Sobol's quasirandom sequence generator". ACM           =
//=     Transactions on Mathematical Software 14(1), 1988, pp. 88-100.      =
//=     PDF: doc/references/[BRAT1988]_*.pdf                                =
//= [JOE2003] Joe, Stephen and Kuo, Frances Y. "Remark on Algorithm 659:    =
//=     Implementing Sobol's quasirandom sequence generator". ACM           =
//=     Transactions on Mathematical Software 29(1), 2003, pp. 49-57.       =
//=     PDF: doc/references/[JOE2003]_*.pdf                                 =

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";
import { SobolDirectionNumbers } from "./SobolDirectionNumbers.js";

/**
Sobol' low-discrepancy sequence in base 2 [SOBO1967], up to 5 dimensions,
30 bits, with the Gray-code ordering of Antonov and Saleev [ANTO1979] as in
[BRAT1988]. The primitive polynomials and initial direction numbers are
chosen with SobolDirectionNumbers: the RenderPark set (all initial values 1,
so its first points are poor), or the set of [BRAT1988] and [JOE2003]. The
first SKIP + 1 = 65 points are dropped.

Port of cpp `Sobol`. Direction numbers and coordinates stay below 2^30, so
the cpp `int` bit operations are exact with the 32-bit JavaScript ones; the
cpp integer divisions are Math.trunc. The cpp table
`directionNumbers[MAXIMUM_DIMENSION][NUMBER_OF_BITS]` is one Int32Array in
row-major order.
*/
export class Sobol {
    private static readonly MAXIMUM_DIMENSION = 5;
    private static readonly NUMBER_OF_BITS = 30;
    private static readonly SKIP = 64;
    // Largest seed: the index seed + SKIP + 1, and so its Gray code, must fit
    // in NUMBER_OF_BITS bits, one direction number per bit
    private static readonly MAXIMUM_SEED = (1 << Sobol.NUMBER_OF_BITS) - 1 - Sobol.SKIP - 1;
    // Number of sets of direction numbers in SobolDirectionNumbers
    private static readonly NUMBER_OF_SETS = 2;
    // Largest degree of the polynomials used
    private static readonly MAXIMUM_DEGREE = 5;

    // Primitive polynomials over GF(2), coefficients as bits (bit k: x^k),
    // per set and coordinate; 1 (degree 0) marks a coordinate whose direction
    // numbers are all 1
    private static readonly POLYNOMIAL: readonly (readonly number[])[] = [
        // RENDERPARK
        [
            3, // x + 1
            7, // x^2 + x + 1
            11, // x^3 + x + 1
            19, // x^4 + x + 1
            37, // x^5 + x^2 + 1
        ],
        // BRATLEY_FOX_JOE_KUO: Algorithm 659 POLY(2..5), after the all-ones coordinate
        [
            1, // Special case: all direction numbers 1
            3, // x + 1
            7, // x^2 + x + 1
            11, // x^3 + x + 1
            13, // x^3 + x^2 + 1
        ],
    ];

    // Degree of each polynomial
    private static readonly POLYNOMIAL_DEGREE: readonly (readonly number[])[] = [
        [1, 2, 3, 4, 5],
        [0, 1, 2, 3, 3],
    ];

    // Initial values m_1 .. m_d of each polynomial of degree d (cpp zero-fills
    // the entries past d, which are never read)
    private static readonly INITIAL_NUMBERS: readonly (readonly (readonly number[])[])[] = [
        // RENDERPARK: every initial value is 1
        [[1], [1, 1], [1, 1, 1], [1, 1, 1, 1], [1, 1, 1, 1, 1]],
        // BRATLEY_FOX_JOE_KUO: Algorithm 659 VINIT(2..5, 1..3), unchanged in [JOE2003]
        [[], [1], [1, 1], [1, 3, 7], [1, 1, 5]],
    ];

    // 1 / 2^NUMBER_OF_BITS
    private static readonly RECIPROCAL = 1.0 / 1073741824.0;

    private readonly dimension: number;
    private readonly directionNumberSet: SobolDirectionNumbers;
    private readonly directionNumbers: Int32Array = new Int32Array(Sobol.MAXIMUM_DIMENSION * Sobol.NUMBER_OF_BITS);

    /**
    Dimension in [1, 5]; outside it, a fatal error.

    Direction numbers v[i][j] (the odd integers m_(j+1) of [BRAT1988]): for j < d
    the initial values of the set, for j >= d the recurrence of the primitive
    polynomial of degree d [SOBO1967], [BRAT1988]:
    v[j] = v[j - d] xor sum over k = 1..d of 2^k a_k v[j - k], a_k its coefficients
    (a_d = 1). A coordinate with polynomial degree 0 has every v[j] = 1
    */
    public constructor(dimension: number, directionNumberSet: SobolDirectionNumbers) {
        this.dimension = dimension;
        this.directionNumberSet = directionNumberSet;
        if (dimension < 1 || dimension > Sobol.MAXIMUM_DIMENSION) {
            Logger.reportMessage(
                "Sobol",
                Logger.FATAL_ERROR,
                "Sobol",
                JavaString.format("Dimension %d outside [1, %d]", dimension, Sobol.MAXIMUM_DIMENSION).toString(),
            );
            this.dimension = 1;
        }

        const B = Sobol.NUMBER_OF_BITS;
        const v = this.directionNumbers;
        const set = directionNumberSet === SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO ? 1 : 0;
        for (let i = 0; i < this.dimension; i++) {
            const d = Sobol.POLYNOMIAL_DEGREE[set]![i]!;
            if (d === 0) {
                for (let j = 0; j < B; j++) {
                    v[i * B + j] = 1;
                }
                continue;
            }
            for (let j = 0; j < d; j++) {
                v[i * B + j] = Sobol.INITIAL_NUMBERS[set]![i]![j]!;
            }
            for (let j = d; j < B; j++) {
                v[i * B + j] = v[i * B + j - d]!;
                let save = Sobol.POLYNOMIAL[set]![i]!;
                let m = 1 << d;
                for (let k = d; k > 0; k--) {
                    v[i * B + j] = v[i * B + j]! ^ (m * (save % 2) * v[i * B + j - k]!);
                    save = Math.trunc(save / 2);
                    m = Math.trunc(m / 2);
                }
            }
        }
    }

    public getDimension(): number {
        return this.dimension;
    }

    public getDirectionNumberSet(): SobolDirectionNumbers {
        return this.directionNumberSet;
    }

    /** Number of leading points dropped: point seed is the one of index seed + getSkip() + 1 */
    public getSkip(): number {
        return Sobol.SKIP;
    }

    /** Largest seed getPoint accepts */
    public getMaximumSeed(): number {
        return Sobol.MAXIMUM_SEED;
    }

    /**
    Writes the getDimension() coordinates of point seed + getSkip() + 1 into x.

    The point with index n = seed + SKIP + 1 is the xor of the direction numbers
    selected by the bits of the Gray code of n, n xor (n >> 1) [ANTO1979]
    */
    public getPoint(seed: number, x: number[]): void {
        if (seed < 0 || seed > Sobol.MAXIMUM_SEED) {
            Logger.reportMessage(
                "Sobol",
                Logger.FATAL_ERROR,
                "getPoint",
                JavaString.format("Seed %d outside [0, %d]", seed, Sobol.MAXIMUM_SEED).toString(),
            );
            return;
        }

        const B = Sobol.NUMBER_OF_BITS;
        const index = seed + Sobol.SKIP + 1;
        for (let i = 0; i < this.dimension; i++) {
            let coordinate = 0;
            let c = 1;
            let gray = index ^ (index >> 1);
            while (gray !== 0) {
                if ((gray & 1) !== 0) {
                    coordinate = coordinate ^ (this.directionNumbers[i * B + c - 1]! << (B - c));
                }
                c++;
                gray >>= 1;
            }
            x[i] = coordinate * Sobol.RECIPROCAL;
        }
    }
}
