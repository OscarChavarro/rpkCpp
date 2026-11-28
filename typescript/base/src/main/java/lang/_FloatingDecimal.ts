/**
Exact decimal and hexadecimal floating-point literal conversion, for the cases
where a binary64 parse followed by a binary32 rounding (two roundings) can give
a different float than Java's `Float.parseFloat`, which rounds the exact value
once (`jdk.internal.math.FloatingDecimal`).

The literal has already been validated and trimmed by `Double.parseDouble`;
the optional `f`/`F`/`d`/`D` suffix may still be present.
*/

const DECIMAL = /^([+-]?)(\d*)(?:\.(\d*))?(?:[eE]([+-]?\d+))?[fFdD]?$/;
const HEXADECIMAL = /^([+-]?)0[xX]([\da-fA-F]*)(?:\.([\da-fA-F]*))?[pP]([+-]?\d+)[fFdD]?$/;

function bitLength(value: bigint): number {
    return value === 0n ? 0 : value.toString(2).length;
}

/**
The exact value of a validated literal as sign, numerator and denominator.
@return null if the literal is not a finite decimal or hexadecimal number
*/
export function exactLiteralValue(
    literal: string,
): { negative: boolean; numerator: bigint; denominator: bigint } | null {
    const decimal = DECIMAL.exec(literal);
    if (decimal !== null) {
        const fraction = decimal[3] ?? "";
        const digits = (decimal[2] ?? "") + fraction;
        const exponent = Number(decimal[4] ?? "0") - fraction.length;
        const significand = BigInt(digits === "" ? "0" : digits);
        return {
            negative: decimal[1] === "-",
            numerator: exponent >= 0 ? significand * 10n ** BigInt(exponent) : significand,
            denominator: exponent >= 0 ? 1n : 10n ** BigInt(-exponent),
        };
    }
    const hexadecimal = HEXADECIMAL.exec(literal);
    if (hexadecimal !== null) {
        const fraction = hexadecimal[3] ?? "";
        const digits = (hexadecimal[2] ?? "") + fraction;
        const exponent = Number(hexadecimal[4]) - 4 * fraction.length;
        const significand = BigInt("0x" + (digits === "" ? "0" : digits));
        return {
            negative: hexadecimal[1] === "-",
            numerator: exponent >= 0 ? significand << BigInt(exponent) : significand,
            denominator: exponent >= 0 ? 1n : 1n << BigInt(-exponent),
        };
    }
    return null;
}

/**
`numerator / denominator` rounded once to binary32, ties to even, with the
binary32 subnormal range and overflow to infinity.
*/
export function roundToBinary32(negative: boolean, numerator: bigint, denominator: bigint): number {
    const sign = negative ? -1 : 1;
    if (numerator === 0n) return sign * 0;
    // Choose q so that the quotient numerator / (denominator * 2^q) has 24 bits
    let q = bitLength(numerator) - bitLength(denominator) - 24;
    const quotient = (exponent: number): bigint =>
        exponent >= 0 ? numerator / (denominator << BigInt(exponent)) : (numerator << BigInt(-exponent)) / denominator;
    while (quotient(q) >= 1n << 24n) q++;
    while (quotient(q) < 1n << 23n) q--;
    // Subnormal: the step is fixed at 2^-149
    if (q < -149) q = -149;
    const scaledNumerator = q >= 0 ? numerator : numerator << BigInt(-q);
    const scaledDenominator = q >= 0 ? denominator << BigInt(q) : denominator;
    let mantissa = scaledNumerator / scaledDenominator;
    const twiceRemainder = 2n * (scaledNumerator - mantissa * scaledDenominator);
    if (twiceRemainder > scaledDenominator || (twiceRemainder === scaledDenominator && (mantissa & 1n) === 1n)) {
        mantissa++;
    }
    if (mantissa === 1n << 24n) {
        mantissa = 1n << 23n;
        q++;
    }
    // 2^q is exact in binary64 over the whole binary32 range
    const magnitude = Number(mantissa) * 2 ** q;
    return sign * (magnitude > 3.4028234663852886e38 ? Infinity : magnitude);
}
