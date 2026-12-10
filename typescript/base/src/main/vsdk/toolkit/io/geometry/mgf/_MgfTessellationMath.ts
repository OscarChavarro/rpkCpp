import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";

export class _MgfTessellationMath {
    public static readonly MGF_PV_SIZE = 24;
    private static readonly FORMAT_PRECISION = 12;

    private constructor() {}

    /**
    The significant digits of the exact value of a positive finite double,
    rounded half to even to FORMAT_PRECISION digits (as Java's BigDecimal
    with a MathContext), and the decimal exponent of the first one
    */
    private static roundedDigits(value: number): { digits: string; exponent: number } {
        const bits = new DataView(new ArrayBuffer(8));
        bits.setFloat64(0, value);
        const high = bits.getUint32(0);
        const low = bits.getUint32(4);
        const biasedExponent = (high >>> 20) & 0x7ff;
        let mantissa = (BigInt(high & 0xfffff) << 32n) | BigInt(low);
        let binaryExponent: number;
        if (biasedExponent === 0) {
            binaryExponent = -1074;
        } else {
            mantissa |= 1n << 52n;
            binaryExponent = biasedExponent - 1075;
        }
        // value = integer * 10^-scale, exactly
        let integer: bigint;
        let scale: number;
        if (binaryExponent >= 0) {
            integer = mantissa << BigInt(binaryExponent);
            scale = 0;
        } else {
            integer = mantissa * 5n ** BigInt(-binaryExponent);
            scale = -binaryExponent;
        }
        let digits = integer.toString();
        let exponent = digits.length - 1 - scale;
        const precision = _MgfTessellationMath.FORMAT_PRECISION;
        if (digits.length > precision) {
            const kept = digits.substring(0, precision);
            const rest = digits.substring(precision);
            let up: boolean;
            if (rest.charAt(0) > "5") {
                up = true;
            } else if (rest.charAt(0) < "5") {
                up = false;
            } else if (/[1-9]/.test(rest.substring(1))) {
                up = true;
            } else {
                // A tie: to the even digit
                up = (kept.charCodeAt(precision - 1) - 48) % 2 === 1;
            }
            digits = up ? (BigInt(kept) + 1n).toString() : kept;
            if (digits.length > precision) {
                // 99...9 rounded up to 100...0
                digits = digits.substring(0, precision);
                exponent++;
            }
        }
        return { digits, exponent };
    }

    /**
    The value as C's printf "%.12g" writes it: the exact value of the double
    rounded half to even to 12 significant digits, without trailing zeros
    */
    public static formatFloat(value: number): string {
        if (Number.isNaN(value)) {
            return "nan";
        }
        const negative = value < 0.0 || (value === 0.0 && 1.0 / value < 0.0);
        const sign = negative ? "-" : "";
        if (!Number.isFinite(value)) {
            return sign + "inf";
        }
        if (value === 0.0) {
            return sign + "0";
        }
        const rounded = _MgfTessellationMath.roundedDigits(Math.abs(value));
        const exponent = rounded.exponent;
        let digits = rounded.digits;
        // Significant digits without trailing zeros
        let end = digits.length;
        while (end > 1 && digits.charAt(end - 1) === "0") {
            end--;
        }
        digits = digits.substring(0, end);
        let text = sign;
        if (exponent < -4 || exponent >= _MgfTessellationMath.FORMAT_PRECISION) {
            text += digits.charAt(0);
            if (digits.length > 1) {
                text += "." + digits.substring(1);
            }
            text += exponent < 0 ? "e-" : "e+";
            const magnitude = Math.abs(exponent);
            if (magnitude < 10) {
                text += "0";
            }
            text += String(magnitude);
        } else if (exponent < 0) {
            text += "0.";
            for (let i = -1; i > exponent; i--) {
                text += "0";
            }
            text += digits;
        } else if (digits.length > exponent + 1) {
            text += digits.substring(0, exponent + 1) + "." + digits.substring(exponent + 1);
        } else {
            text += digits;
            for (let i = digits.length; i < exponent + 1; i++) {
                text += "0";
            }
        }
        return text;
    }

    /**
    Compute u and v given w (normalized)
    @return {u, v}
    */
    public static mgfMakeAxes(w: Vector3Dd, epsilon: number): Vector3Dd[] {
        const vArr = [0.0, 0.0, 0.0];
        const wArr = [w.x(), w.y(), w.z()];
        let i: number;
        for (i = 0; i < 3; i++) {
            if (wArr[i]! > -0.6 && wArr[i]! < 0.6) {
                break;
            }
        }
        if (i < 3) {
            vArr[i] = 1.0;
        }
        let v = new Vector3Dd(vArr[0]!, vArr[1]!, vArr[2]!);
        const u = [v.crossProduct(w)];
        _MgfTessellationMath.normalizeAndGivePreviousNorm(u, epsilon);
        v = w.crossProduct(u[0]!);
        return [u[0]!, v];
    }

    /**
    Normalize a vector, return old magnitude
    @param vector vector[0] is normalized in place
    */
    public static normalizeAndGivePreviousNorm(vector: Vector3Dd[], epsilon: number): number {
        let len = vector[0]!.dotProduct(vector[0]!); // Note: this starts being length ^ 2
        if (len <= 0.0) {
            return 0.0;
        }
        if (len <= 1.0 + epsilon && len >= 1.0 - epsilon) {
            // First order approximation
            len = 0.5 + 0.5 * len;
        } else {
            len = Math.sqrt(len);
        }
        vector[0] = new Vector3Dd(vector[0]!.x() / len, vector[0]!.y() / len, vector[0]!.z() / len);
        return len;
    }

    public static isNull(vector: Vector3Dd, epsilon: number): boolean {
        return vector.dotProduct(vector) <= epsilon * epsilon;
    }

    /**
    Tests whether two floating point numbers are equal within the given tolerance
    */
    public static doubleEqual(a: number, b: number, tolerance: number): boolean {
        return a - b > -tolerance && a - b < tolerance;
    }

    // x, or 0 when it is within epsilon of 0
    public static roundDeltaToZero(x: number, epsilon: number): number {
        if (x <= epsilon && x >= -epsilon) {
            return 0;
        }
        return x;
    }
}
