/**
The number and name formats of MGF words. The C++ reader reads the numbers
with strtod and strtol: parseFloat and parseInt give their results here.

TypeScript port note: parseInt gives a `bigint`, as Java's `long`: the
callers narrow it with toInt and toShort, as Java's `(int)` and `(short)`
casts do.
*/
export class _MgfTokenValidator {
    private static readonly LONG_MAX_VALUE = 9223372036854775807n;
    private static readonly LONG_MIN_VALUE = -9223372036854775808n;

    private constructor() {}

    private static isAsciiCode(value: string): boolean {
        const code = value.charCodeAt(0);
        return code >= 0 && code <= 127;
    }

    private static isAsciiGraph(value: string): boolean {
        const code = value.charCodeAt(0);
        return code >= 33 && code <= 126;
    }

    // C's isspace
    private static isSpace(c: string): boolean {
        return c === " " || c === "\t" || c === "\n" || c === "\u000B" || c === "\f" || c === "\r";
    }

    private static isDigit(c: string): boolean {
        return c >= "0" && c <= "9" && c.length === 1;
    }

    // Java's Character.isLetter for the ASCII codes
    private static isAsciiLetter(c: string): boolean {
        return (c >= "A" && c <= "Z") || (c >= "a" && c <= "z");
    }

    // The character at index, '\0' past the end, as in a C string
    private static at(text: string, index: number): string {
        return index < text.length ? text.charAt(index) : "\0";
    }

    /** Java's `(int)` cast of a `long` */
    public static toInt(value: bigint): number {
        return Number(BigInt.asIntN(32, value));
    }

    /** Java's `(short)` cast of a `long` */
    public static toShort(value: bigint): number {
        return Number(BigInt.asIntN(16, value));
    }

    /**
    Skip integer in string
    @return the index after it, or -1 when there is none
    */
    private static skipInt(text: string, start: number): number {
        let index = start;
        while (_MgfTokenValidator.isSpace(_MgfTokenValidator.at(text, index))) {
            index++;
        }
        if (_MgfTokenValidator.at(text, index) === "-" || _MgfTokenValidator.at(text, index) === "+") {
            index++;
        }
        if (!_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, index))) {
            return -1;
        }
        do {
            index++;
        } while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, index)));
        return index;
    }

    /**
    Skip double in string
    @return the index after it, or -1 when there is none
    */
    private static skipFloat(text: string, start: number): number {
        let startIndex = start;
        while (_MgfTokenValidator.isSpace(_MgfTokenValidator.at(text, startIndex))) {
            startIndex++;
        }
        if (_MgfTokenValidator.at(text, startIndex) === "-" || _MgfTokenValidator.at(text, startIndex) === "+") {
            startIndex++;
        }
        let currentIndex = startIndex;
        while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, currentIndex))) {
            currentIndex++;
        }
        if (_MgfTokenValidator.at(text, currentIndex) === ".") {
            currentIndex++;
            startIndex++;
            while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, currentIndex))) {
                currentIndex++;
            }
        }
        if (currentIndex === startIndex) {
            return -1;
        }
        if (_MgfTokenValidator.at(text, currentIndex) === "e" || _MgfTokenValidator.at(text, currentIndex) === "E") {
            return _MgfTokenValidator.skipInt(text, currentIndex + 1);
        }
        return currentIndex;
    }

    /**
    Check integer format with delimiter set (the end of the text is one)
    */
    public static isIntDelimited(text: string, delimiters: string): boolean {
        const cp = _MgfTokenValidator.skipInt(text, 0);
        return cp >= 0 && (cp === text.length || delimiters.indexOf(text.charAt(cp)) >= 0);
    }

    /**
    Check double format with delimiter set (the end of the text is one)
    */
    public static isFloatDelimited(text: string, delimiters: string): boolean {
        const cp = _MgfTokenValidator.skipFloat(text, 0);
        return cp >= 0 && (cp === text.length || delimiters.indexOf(text.charAt(cp)) >= 0);
    }

    /**
    Check double format
    */
    public static isFloat(text: string): boolean {
        return _MgfTokenValidator.skipFloat(text, 0) === text.length;
    }

    /**
    Check integer format
    */
    public static isInt(text: string): boolean {
        return _MgfTokenValidator.skipInt(text, 0) === text.length;
    }

    /**
    Check for legal identifier name
    */
    public static isName(text: string): boolean {
        let index = 0;
        while (_MgfTokenValidator.at(text, index) === "_") {
            // skip leading underscores
            index++;
        }
        const first = _MgfTokenValidator.at(text, index);
        if (!_MgfTokenValidator.isAsciiCode(first) || !_MgfTokenValidator.isAsciiLetter(first)) {
            // start with a letter
            return false;
        }
        let tokenIndex = index + 1;
        while (
            _MgfTokenValidator.isAsciiCode(_MgfTokenValidator.at(text, tokenIndex)) &&
            _MgfTokenValidator.isAsciiGraph(_MgfTokenValidator.at(text, tokenIndex))
        ) {
            // all visible characters
            tokenIndex++;
        }
        return tokenIndex === text.length; // nothing else
    }

    /**
    The value strtod gives for a word of the isFloat format: the decimal
    number rounded to the nearest double. 0 when the word does not start
    with one.
    */
    public static parseFloat(text: string): number {
        let index = 0;
        while (_MgfTokenValidator.isSpace(_MgfTokenValidator.at(text, index))) {
            index++;
        }
        const start = index;
        if (_MgfTokenValidator.at(text, index) === "-" || _MgfTokenValidator.at(text, index) === "+") {
            index++;
        }
        let digits = 0;
        while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, index))) {
            index++;
            digits++;
        }
        if (_MgfTokenValidator.at(text, index) === ".") {
            index++;
            while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, index))) {
                index++;
                digits++;
            }
        }
        if (digits === 0) {
            return 0.0;
        }
        if (_MgfTokenValidator.at(text, index) === "e" || _MgfTokenValidator.at(text, index) === "E") {
            let exponent = index + 1;
            if (_MgfTokenValidator.at(text, exponent) === "-" || _MgfTokenValidator.at(text, exponent) === "+") {
                exponent++;
            }
            if (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, exponent))) {
                index = exponent;
                while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, index))) {
                    index++;
                }
            }
        }
        // Number() rounds the decimal to the nearest double, as Java's
        // Double.parseDouble
        return Number(text.substring(start, index));
    }

    /**
    The value strtol (base 10) gives: the leading integer, saturated to the
    range of a 64 bit long; 0 when the word does not start with one
    */
    public static parseInt(text: string): bigint {
        let index = 0;
        while (_MgfTokenValidator.isSpace(_MgfTokenValidator.at(text, index))) {
            index++;
        }
        let negative = false;
        if (_MgfTokenValidator.at(text, index) === "-" || _MgfTokenValidator.at(text, index) === "+") {
            negative = _MgfTokenValidator.at(text, index) === "-";
            index++;
        }
        let value = 0n;
        let saturated = false;
        while (_MgfTokenValidator.isDigit(_MgfTokenValidator.at(text, index))) {
            const digit = BigInt(text.charCodeAt(index) - 48);
            if (!saturated) {
                if (value > (_MgfTokenValidator.LONG_MAX_VALUE - digit) / 10n) {
                    saturated = true;
                } else {
                    value = value * 10n + digit;
                }
            }
            index++;
        }
        if (saturated) {
            return negative ? _MgfTokenValidator.LONG_MIN_VALUE : _MgfTokenValidator.LONG_MAX_VALUE;
        }
        return negative ? -value : value;
    }
}
