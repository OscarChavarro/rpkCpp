/**
C `printf` formatting (internal to `String.format`, `Formatter` and
`PrintStream.printf`, which take C format strings), with the numeric texts
of Java's `Formatter`.
*/
export class _CFormatter {
    private constructor() {}

    private static argToText(arg: unknown): string {
        if (arg === null) {
            return "null";
        }
        if (arg === undefined) {
            return "undefined";
        }
        return String(arg);
    }

    /**
    Java's `%e`: `FormattedFloatingDecimal` rounds, half up, the decimal
    digits of `Double.toString` (the shortest ones that round-trip), not the
    exact binary value as `toExponential(n)` does, so `4.9E-324` formats as
    `4.900000E-324` and a double-rounding tie rounds up.
    */
    private static exponentialText(value: number, fractionDigits: number): string {
        const sign = value < 0 || Object.is(value, -0) ? "-" : "";
        const magnitude = Math.abs(value);
        let digits: string;
        let exponent: number;
        if (magnitude === 0) {
            digits = "0";
            exponent = 0;
        } else {
            const [mantissa, exponentText] = magnitude.toExponential().split("e");
            digits = mantissa!.replace(".", "");
            exponent = Number(exponentText);
        }
        const wanted = fractionDigits + 1;
        if (digits.length > wanted) {
            const roundUp = digits.charCodeAt(wanted) >= 0x35; /* '5' */
            const kept = digits.substring(0, wanted).split("");
            if (roundUp) {
                let k = wanted - 1;
                while (k >= 0) {
                    if (kept[k] === "9") {
                        kept[k] = "0";
                        k--;
                    } else {
                        kept[k] = String.fromCharCode(kept[k]!.charCodeAt(0) + 1);
                        break;
                    }
                }
                if (k < 0) {
                    kept.unshift("1");
                    kept.pop();
                    exponent++;
                }
            }
            digits = kept.join("");
        } else {
            digits = digits.padEnd(wanted, "0");
        }
        const fraction = digits.substring(1);
        const exponentDigits = String(Math.abs(exponent)).padStart(2, "0");
        return (
            sign +
            digits.charAt(0) +
            (fraction.length > 0 ? "." + fraction : "") +
            "e" +
            (exponent < 0 ? "-" : "+") +
            exponentDigits
        );
    }

    private static generalFloatText(value: number, precision: number): string {
        if (!Number.isFinite(value)) {
            return String(value);
        }
        const significantDigits = precision === 0 ? 1 : precision;
        const magnitude = Math.abs(value);
        if (magnitude === 0) {
            return (0).toFixed(significantDigits - 1);
        }
        if (magnitude >= 1e-4 && magnitude < Math.pow(10, significantDigits)) {
            return value.toPrecision(significantDigits);
        }
        return _CFormatter.exponentialText(value, significantDigits - 1);
    }

    private static padText(text: string, flags: string, width: number): string {
        if (text.length >= width) {
            return text;
        }
        if (flags.indexOf("-") >= 0) {
            return text.padEnd(width, " ");
        }
        if (flags.indexOf("0") >= 0) {
            const signLength = text.startsWith("-") || text.startsWith("+") ? 1 : 0;
            return text.slice(0, signLength) + text.slice(signLength).padStart(width - signLength, "0");
        }
        return text.padStart(width, " ");
    }

    private static signText(text: string, value: number, flags: string): string {
        if (value >= 0 || Number.isNaN(value)) {
            if (flags.indexOf("+") >= 0) {
                return "+" + text;
            }
            if (flags.indexOf(" ") >= 0) {
                return " " + text;
            }
        }
        return text;
    }

    public static toString(formatText: string, args: unknown[]): string {
        let result = "";
        let argIndex = 0;
        let i = 0;
        const n = formatText.length;

        while (i < n) {
            const c = formatText.charAt(i);
            if (c !== "%") {
                result += c;
                i++;
                continue;
            }

            let j = i + 1;
            let flags = "";
            while (j < n && "-#+ 0,(".indexOf(formatText.charAt(j)) >= 0) {
                flags += formatText.charAt(j);
                j++;
            }

            let widthText = "";
            while (j < n && formatText.charAt(j) >= "0" && formatText.charAt(j) <= "9") {
                widthText += formatText.charAt(j);
                j++;
            }

            let hasPrecision = false;
            let precisionText = "";
            if (j < n && formatText.charAt(j) === ".") {
                hasPrecision = true;
                j++;
                while (j < n && formatText.charAt(j) >= "0" && formatText.charAt(j) <= "9") {
                    precisionText += formatText.charAt(j);
                    j++;
                }
            }

            if (j >= n) {
                result += formatText.slice(i);
                break;
            }

            const conversion = formatText.charAt(j);
            const width = widthText.length > 0 ? parseInt(widthText, 10) : 0;
            const precision = precisionText.length > 0 ? parseInt(precisionText, 10) : 0;
            i = j + 1;

            if (conversion === "%") {
                result += "%";
                continue;
            }
            if (conversion === "n") {
                result += "\n";
                continue;
            }

            const arg = args[argIndex];
            argIndex++;
            let text: string;

            switch (conversion) {
                case "d": {
                    const value = Math.trunc(Number(arg));
                    text = _CFormatter.signText(String(value), value, flags);
                    break;
                }
                case "o": {
                    text = Math.trunc(Number(arg)).toString(8);
                    break;
                }
                case "x":
                case "X": {
                    text = Math.trunc(Number(arg)).toString(16);
                    if (conversion === "X") {
                        text = text.toUpperCase();
                    }
                    break;
                }
                case "f": {
                    const value = Number(arg);
                    const fractionDigits = hasPrecision ? precision : 6;
                    text = Number.isFinite(value)
                        ? _CFormatter.signText(value.toFixed(fractionDigits), value, flags)
                        : String(value);
                    break;
                }
                case "e":
                case "E": {
                    const value = Number(arg);
                    const fractionDigits = hasPrecision ? precision : 6;
                    text = Number.isFinite(value)
                        ? _CFormatter.signText(_CFormatter.exponentialText(value, fractionDigits), value, flags)
                        : String(value);
                    if (conversion === "E") {
                        text = text.toUpperCase();
                    }
                    break;
                }
                case "g":
                case "G": {
                    const value = Number(arg);
                    text = _CFormatter.signText(
                        _CFormatter.generalFloatText(value, hasPrecision ? precision : 6),
                        value,
                        flags,
                    );
                    if (conversion === "G") {
                        text = text.toUpperCase();
                    }
                    break;
                }
                case "c": {
                    text = typeof arg === "number" ? String.fromCharCode(arg) : _CFormatter.argToText(arg).charAt(0);
                    break;
                }
                case "b":
                case "B": {
                    text = arg === null || arg === undefined || arg === false ? "false" : "true";
                    if (conversion === "B") {
                        text = text.toUpperCase();
                    }
                    break;
                }
                case "s":
                case "S": {
                    text = _CFormatter.argToText(arg);
                    if (hasPrecision) {
                        text = text.slice(0, precision);
                    }
                    if (conversion === "S") {
                        text = text.toUpperCase();
                    }
                    break;
                }
                default: {
                    text = formatText.slice(
                        i - 1 - flags.length - widthText.length - (hasPrecision ? precisionText.length + 1 : 0) - 1,
                        i,
                    );
                    argIndex--;
                    break;
                }
            }

            result += _CFormatter.padText(text, flags, width);
        }

        return result;
    }
}
