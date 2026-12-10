import { _CFormatter } from "../util/_CFormatter.js";

export class String {
    private value: string;

    public constructor(text?: String | string | null) {
        if (text instanceof String) {
            this.value = text.toString();
            return;
        }
        if (typeof text === "string") {
            this.value = text;
            return;
        }
        this.value = "";
    }

    public dispose(): void {
        this.value = "";
    }

    public assign(other: String): String {
        this.value = other.toString();
        return this;
    }

    public length(): number {
        return this.value.length;
    }

    public isEmpty(): boolean {
        return this.value.length === 0;
    }

    public charAt(index: number): string {
        if (index < 0 || index >= this.value.length) {
            return "\0";
        }
        return this.value.charAt(index);
    }

    public equals(other: String | string | null): boolean {
        if (other === null) {
            return this.value === "";
        }
        if (other instanceof String) {
            return this.value === other.toString();
        }
        return this.value === other;
    }

    public substring(beginIndex: number): String;
    public substring(beginIndex: number, endIndex: number): String;
    public substring(beginIndex: number, endIndex?: number): String {
        const sourceLength = this.length();
        const safeBegin = beginIndex < 0 ? 0 : beginIndex;
        const safeEnd = endIndex === undefined ? sourceLength : endIndex > sourceLength ? sourceLength : endIndex;

        if (safeBegin >= sourceLength || safeEnd <= safeBegin) {
            return new String();
        }

        return new String(this.value.slice(safeBegin, safeEnd));
    }

    public indexOf(token: string | number, fromIndex = 0): number {
        const safeFromIndex = fromIndex < 0 ? 0 : fromIndex;
        if (safeFromIndex >= this.value.length) {
            return -1;
        }

        const searchToken = typeof token === "number" ? globalThis.String.fromCharCode(token) : token;
        return this.value.indexOf(searchToken, safeFromIndex);
    }

    public startsWith(prefix: string | null): boolean {
        if (prefix === null) {
            return false;
        }
        return this.value.startsWith(prefix);
    }

    /**
    `String.lastIndexOf(int)`, `String.lastIndexOf(String)` and their
    `fromIndex` overloads: the last occurrence that starts at `fromIndex` or
    before (-1 when there is none, or when `fromIndex` is negative).
    */
    public lastIndexOf(token: String | string | number, fromIndex = this.value.length): number {
        if (fromIndex < 0) {
            return -1;
        }
        const searchToken = typeof token === "number" ? globalThis.String.fromCharCode(token) : token.toString();
        return this.value.lastIndexOf(searchToken, fromIndex);
    }

    /**
    `String.compareTo(String)`: lexicographic order of the characters.
    @return a negative number, zero or a positive number when this string
    goes before, is equal to or goes after `other`
    */
    public compareTo(other: String | string): number {
        const text = other.toString();
        const limit = globalThis.Math.min(this.value.length, text.length);
        for (let i = 0; i < limit; i++) {
            const difference = this.value.charCodeAt(i) - text.charCodeAt(i);
            if (difference !== 0) {
                return difference;
            }
        }
        return this.value.length - text.length;
    }

    /**
    `String.toUpperCase()`, by the rules of no particular language (as
    `toUpperCase(Locale.ROOT)`)
    */
    public toUpperCase(): String {
        return new String(this.value.toUpperCase());
    }

    /**
    `String.toLowerCase()`, by the rules of no particular language (as
    `toLowerCase(Locale.ROOT)`)
    */
    public toLowerCase(): String {
        return new String(this.value.toLowerCase());
    }

    /**
    `String.equalsIgnoreCase(String)`: the same length, and each pair of
    UTF-16 units equal, equal in upper case, or equal in lower case after
    the upper case (as JDK 17 `regionMatches(true, ...)`). The units are
    compared one by one, without copies of the strings.
    @return false when `other` is null
    */
    public equalsIgnoreCase(other: String | string | null): boolean {
        if (other === null) {
            return false;
        }
        const text = other.toString();
        if (text.length !== this.value.length) {
            return false;
        }
        for (let i = 0; i < text.length; i++) {
            const a = this.value.charAt(i);
            const b = text.charAt(i);
            if (a === b) {
                continue;
            }
            const upperA = String.toUpperCaseUnit(a);
            const upperB = String.toUpperCaseUnit(b);
            if (upperA === upperB) {
                continue;
            }
            if (String.toLowerCaseUnit(upperA) === String.toLowerCaseUnit(upperB)) {
                continue;
            }
            return false;
        }
        return true;
    }

    /**
    `Character.toUpperCase(char)`: the upper case of a UTF-16 unit when it
    is one unit, or the unit (JavaScript gives the full mapping, as "SS" for
    "ß", where Java gives the simple one)
    */
    private static toUpperCaseUnit(unit: string): string {
        const upper = unit.toUpperCase();
        return upper.length === 1 ? upper : unit;
    }

    /**
    `Character.toLowerCase(char)`: the lower case of a UTF-16 unit when it
    is one unit, or the unit; the only unit whose full mapping is longer,
    U+0130, is "i" in Java
    */
    private static toLowerCaseUnit(unit: string): string {
        if (unit === "İ") {
            return "i";
        }
        const lower = unit.toLowerCase();
        return lower.length === 1 ? lower : unit;
    }

    /** Emulation of `String.format`, with the conversions of C `printf`. */
    public static format(formatText: string | null, ...args: unknown[]): String {
        if (formatText === null) {
            return new String();
        }
        return new String(_CFormatter.toString(formatText, args));
    }

    public toString(): string {
        return this.value;
    }
}
