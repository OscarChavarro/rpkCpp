/**
Conversions of command line values that report failure instead of throwing:
the whole text must be the number, with no leading or trailing characters.
The numbers follow the C library (`strtol`, `strtod`) of the C++ port: a
decimal text gives the same double in every port.

Where the C++ port writes the number to an out parameter and returns
whether the text is a number, these functions return the number, or null.
*/
export class CommandLineValueParser {
    private static readonly INTEGER_MINIMUM = -2147483648n;
    private static readonly INTEGER_MAXIMUM = 2147483647n;
    private static readonly LONG_MINIMUM = -9223372036854775808n;
    private static readonly LONG_MAXIMUM = 9223372036854775807n;

    private constructor() {}

    /**
    The decimal integer of `strtol` with base 10, on the whole text: the
    C library skips leading white space, but the text may not start with a
    space or a tab
    */
    private static parseDecimal(text: string): bigint | null {
        if (text.length === 0 || text.charAt(0) === " " || text.charAt(0) === "\t") {
            return null;
        }
        const body = text.replace(/^[ \t\n\v\f\r]+/, "");
        if (!/^[+-]?[0-9]+$/.test(body)) {
            return null;
        }
        return BigInt(body);
    }

    /**
    @return the value when `text` is a decimal integer that fits in an `int`,
    or null
    */
    public static parseInteger(text: string): number | null {
        const parsed = CommandLineValueParser.parseDecimal(text);
        if (
            parsed === null ||
            parsed < CommandLineValueParser.INTEGER_MINIMUM ||
            parsed > CommandLineValueParser.INTEGER_MAXIMUM
        ) {
            return null;
        }
        return Number(parsed);
    }

    /**
    @return the value when `text` is a decimal integer that fits in a `long`
    (a 64 bit integer, as `java/lang/Long`), or null
    */
    public static parseLong(text: string): bigint | null {
        const parsed = CommandLineValueParser.parseDecimal(text);
        if (
            parsed === null ||
            parsed < CommandLineValueParser.LONG_MINIMUM ||
            parsed > CommandLineValueParser.LONG_MAXIMUM
        ) {
            return null;
        }
        return parsed;
    }

    /**
    @return the value when `text` is a number for `strtod` (decimal or
    exponent notation; `inf` and `nan` are rejected), or null
    */
    public static parseDouble(text: string): number | null {
        if (text.length === 0 || text.charAt(0) === " " || text.charAt(0) === "\t") {
            return null;
        }
        // Only digits, signs, a point and an exponent: no "inf", "nan" or hexadecimal
        if (!/^[+-]?([0-9]+\.?[0-9]*|\.[0-9]+)([eE][+-]?[0-9]+)?$/.test(text)) {
            return null;
        }
        // Correctly rounded, as glibc's strtod
        return Number(text);
    }

    /**
    Parses the numbers with `parseDouble` into `values`.
    @return -1 when all of them are numbers, or the index of the first one
    that is not
    */
    public static parseDoubles(texts: readonly string[], count: number, values: number[]): number {
        for (let i = 0; i < count; i++) {
            const parsed = CommandLineValueParser.parseDouble(texts[i] ?? "");
            if (parsed === null) {
                return i;
            }
            values[i] = parsed;
        }
        return -1;
    }

    /**
    Splits `text` at the commas.
    @return the pieces
    */
    public static splitAtCommas(text: string): string[] {
        return text.split(",");
    }
}
