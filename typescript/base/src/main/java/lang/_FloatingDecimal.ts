/**
Exact decimal and hexadecimal floating-point literal conversion, for the cases
where a binary64 parse followed by a binary32 rounding (two roundings) can give
a different float than Java's `Float.parseFloat`, which rounds the exact value
once (`jdk.internal.math.FloatingDecimal`).

The literal has already been validated and trimmed by `Double.parseDouble`;
the optional `f`/`F`/`d`/`D` suffix may still be present.

It also writes the text of `Double.toString` and `Float.toString` from the
significant digits of a finite, nonzero value.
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

/**
The text that Java's `Double.toString` and `Float.toString` give for a
finite, nonzero value: plain notation from 10^-3 (inclusive) to 10^7
(exclusive), computerized scientific notation ("1.0E10") outside it, and
always at least one digit after the point.
@param negative true for a negative value
@param digits the significant digits, without leading or trailing zeros
except for a single "0"
@param exponent the decimal exponent of the first digit
@param magnitude the absolute value, to choose the notation
*/
export function javaDecimalText(negative: boolean, digits: string, exponent: number, magnitude: number): string {
    const sign = negative ? "-" : "";
    if (magnitude >= 1e-3 && magnitude < 1e7) {
        if (exponent >= 0) {
            const integerPart = digits.slice(0, exponent + 1).padEnd(exponent + 1, "0");
            const fractionPart = digits.slice(exponent + 1);
            return `${sign}${integerPart}.${fractionPart === "" ? "0" : fractionPart}`;
        }
        return `${sign}0.${"0".repeat(-exponent - 1)}${digits}`;
    }
    const fractionPart = digits.slice(1);
    return `${sign}${digits.charAt(0)}.${fractionPart === "" ? "0" : fractionPart}E${exponent}`;
}

/**
The significant digits that Java's `toString` (JDK 19 and later) writes for
a finite, positive value: among the decimals that round to it, those of
minimal length, or of length 1 or 2 when the minimal length is 1, the
closest to the value.
@param magnitude the value
@param maximumDigits the digits that always identify a value of its format
(17 for binary64, 9 for binary32)
@param identifies true if the decimal text reads back as the value
@return the digits, without the decimal point, and the decimal exponent of
the first one
*/
export function shortestDigits(
    magnitude: number,
    maximumDigits: number,
    identifies: (text: string) => boolean,
): { digits: string; exponent: number } {
    for (let precision = 2; precision < maximumDigits; precision++) {
        for (const text of closestDecimals(magnitude, precision)) {
            if (identifies(text)) {
                return splitExponential(text);
            }
        }
    }
    return splitExponential(magnitude.toExponential(maximumDigits - 1));
}

/**
The decimals of the given number of significant digits closest to a value,
as `toExponential` texts: one, or two when the value is halfway between
them, the one with an even last digit first (`toExponential` gives the
larger one).
*/
function closestDecimals(magnitude: number, precision: number): string[] {
    const rounded = magnitude.toExponential(precision - 1);
    const longer = magnitude.toExponential(precision);
    const [longerMantissa] = longer.split("e");
    if (!longerMantissa!.endsWith("5") || !isExactly(magnitude, longer)) {
        return [rounded];
    }
    const [mantissa, exponentText] = rounded.split("e");
    const lastDigit = Number(mantissa!.charAt(mantissa!.length - 1));
    if (lastDigit % 2 === 0) {
        return [rounded];
    }
    // The last digit is odd, so the smaller decimal only changes it
    const smaller = mantissa!.slice(0, -1) + String(lastDigit - 1) + "e" + exponentText;
    return [smaller, rounded];
}

/**
@return true if the `toExponential` text is exactly the value
*/
function isExactly(magnitude: number, text: string): boolean {
    const [mantissa, exponentText] = text.split("e");
    const fraction = mantissa!.split(".")[1] ?? "";
    const decimalDigits = BigInt(mantissa!.replace(".", ""));
    const decimalExponent = Number(exponentText) - fraction.length;

    const view = new DataView(new ArrayBuffer(8));
    view.setFloat64(0, magnitude);
    const bits = view.getBigUint64(0);
    const biasedExponent = Number((bits >> 52n) & 0x7ffn);
    const fractionBits = bits & 0xfffffffffffffn;
    const binaryDigits = biasedExponent === 0 ? fractionBits : fractionBits | (1n << 52n);
    const binaryExponent = (biasedExponent === 0 ? 1 : biasedExponent) - 1075;

    const left = binaryDigits * 2n ** BigInt(Math.max(binaryExponent, 0)) *
        10n ** BigInt(Math.max(-decimalExponent, 0));
    const right = decimalDigits * 10n ** BigInt(Math.max(decimalExponent, 0)) *
        2n ** BigInt(Math.max(-binaryExponent, 0));
    return left === right;
}

/**
Splits the text of `Number.prototype.toExponential` into its significant
digits, without trailing zeros, and its exponent.
*/
export function splitExponential(text: string): { digits: string; exponent: number } {
    const [mantissa, exponentText] = text.split("e");
    const digits = mantissa!.replace(".", "").replace(/(?<=.)0+$/, "");
    return { digits, exponent: Number(exponentText) };
}
