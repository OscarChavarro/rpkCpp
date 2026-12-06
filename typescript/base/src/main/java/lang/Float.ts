import { Double } from "./Double.js";
import { exactLiteralValue, javaDecimalText, roundToBinary32, shortestDigits } from "./_FloatingDecimal.js";

/** Java float helpers. Every returned float value is rounded to IEEE-754 binary32. */
export class Float {
    public static readonly MIN_VALUE = 1.401298464324817e-45;
    public static readonly MIN_NORMAL = 1.1754943508222875e-38;
    public static readonly MAX_VALUE = 3.4028234663852886e38;
    public static readonly POSITIVE_INFINITY = Infinity;
    public static readonly NEGATIVE_INFINITY = -Infinity;
    public static readonly NaN = NaN;
    public static readonly SIZE = 32;
    public static readonly BYTES = 4;

    public static valueOf(value: number | string): number {
        return typeof value === "number" ? Math.fround(value) : Float.parseFloat(value);
    }
    /**
    Java's `Float.parseFloat`: the exact value of the literal rounded once to
    binary32. The binary64 parse followed by `Math.fround` rounds twice, which
    differs only when the binary64 result is exactly the midpoint between two
    adjacent floats; that case is rounded exactly.
    */
    public static parseFloat(text: string): number {
        // Validation, whitespace trimming and the Java exception messages
        const value = Double.parseDouble(text);
        const rounded = Math.fround(value);
        if (rounded === value || Number.isNaN(value)) return rounded;
        const magnitude = Math.abs(value);
        let below = Math.fround(magnitude);
        if (below > magnitude) below = Float.adjacentFloat(below, -1);
        const above = below === Float.MAX_VALUE ? 2 ** 128 : Float.adjacentFloat(below, 1);
        if (magnitude !== (below + above) / 2) return rounded;
        const exact = exactLiteralValue(Float.javaTrim(text));
        return exact === null ? rounded : roundToBinary32(exact.negative, exact.numerator, exact.denominator);
    }

    /** The positive float `steps` binary32 units away from `value` (a positive float). */
    private static adjacentFloat(value: number, steps: number): number {
        Float.conversionFloat[0] = value;
        Float.conversionBits[0] = Float.conversionBits[0]! + steps;
        return Float.conversionFloat[0]!;
    }

    /** `String.trim`: Java removes the code points up to U+0020 at both ends. */
    private static javaTrim(text: string): string {
        // eslint-disable-next-line no-control-regex
        return text.replace(/^[\u0000-\u0020]+|[\u0000-\u0020]+$/g, "");
    }

    private static readonly conversionFloat = new Float32Array(1);
    private static readonly conversionBits = new Uint32Array(Float.conversionFloat.buffer);
    public static isNaN(value: number): boolean {
        return Number.isNaN(value);
    }
    public static isInfinite(value: number): boolean {
        return value === Infinity || value === -Infinity;
    }
    public static isFinite(value: number): boolean {
        return Number.isFinite(value);
    }
    public static compare(left: number, right: number): number {
        if (left < right) return -1;
        if (left > right) return 1;
        const a = Float.floatToIntBits(left);
        const b = Float.floatToIntBits(right);
        return a === b ? 0 : a < b ? -1 : 1;
    }
    public static floatToRawIntBits(value: number): number {
        const view = new DataView(new ArrayBuffer(4));
        view.setFloat32(0, value, false);
        return view.getInt32(0, false);
    }
    public static floatToIntBits(value: number): number {
        return Number.isNaN(value) ? 0x7fc0_0000 : Float.floatToRawIntBits(value);
    }
    public static intBitsToFloat(bits: number): number {
        const view = new DataView(new ArrayBuffer(4));
        view.setInt32(0, bits | 0, false);
        return view.getFloat32(0, false);
    }
    public static hashCode(value: number): number {
        return Float.floatToIntBits(value);
    }
    /**
    The shortest decimal text that `parseFloat` reads back as the same float,
    as Java's `Float.toString` writes it ("0.1" for `0.1f`, not the digits of
    the binary64 value of the float). As `Double.toString`, it follows the
    JDK 19 specification; the earlier JDKs write one more digit for some
    values.
    @param value the value, rounded to binary32 first
    */
    public static toString(value: number): string {
        if (Number.isNaN(value)) return "NaN";
        if (value === Infinity) return "Infinity";
        if (value === -Infinity) return "-Infinity";
        const rounded = Math.fround(value);
        if (rounded === 0) return Object.is(rounded, -0) ? "-0.0" : "0.0";
        const magnitude = Math.abs(rounded);
        const { digits, exponent } = shortestDigits(magnitude, 9, (text) => Math.fround(Number(text)) === magnitude);
        return javaDecimalText(rounded < 0, digits, exponent, magnitude);
    }
}
