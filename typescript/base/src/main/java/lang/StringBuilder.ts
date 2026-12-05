import type { Appendable } from "./Appendable.js";
import { IndexOutOfBoundsException } from "./IndexOutOfBoundsException.js";
import type { String } from "./String.js";

export class StringBuilder implements Appendable {
    private value: string;

    public constructor(text?: StringBuilder | String | string) {
        this.value = text === undefined ? "" : text.toString();
    }

    public dispose(): void {
        this.value = "";
    }

    public assign(other: StringBuilder): StringBuilder {
        this.value = other.toString();
        return this;
    }

    public length(): number {
        return this.value.length;
    }

    public charAt(index: number): string {
        if (index < 0 || index >= this.value.length) {
            return "\0";
        }
        return this.value.charAt(index);
    }

    /**
    `StringBuilder.setLength(int)`: truncates the text, or extends it with
    null characters.
    @throws IndexOutOfBoundsException when `newLength` is negative
    */
    public setLength(newLength: number): void {
        if (newLength < 0) {
            throw new IndexOutOfBoundsException("StringBuilder::setLength: negative length");
        }
        this.value =
            newLength <= this.value.length ? this.value.substring(0, newLength) : this.value.padEnd(newLength, "\0");
    }

    /**
    Java's `append(CharSequence)` and `append(char)`, its
    `append(CharSequence, int, int)`, with the characters of the text from
    `start` to `end` (not included), and its `append(char[], int, int)`, with
    `length` characters from `offset`.
    @throws IndexOutOfBoundsException when the characters are not in the text
    */
    public append(text: String | string | null): StringBuilder;
    public append(text: String | string | null, start: number, end: number): StringBuilder;
    public append(characters: string[], offset: number, length: number): StringBuilder;
    public append(text: String | string | string[] | null, from?: number, to?: number): StringBuilder {
        if (Array.isArray(text)) {
            const end = from! + to!;
            StringBuilder.checkRange(from!, end, text.length);
            this.value += text.slice(from!, end).join("");
            return this;
        }
        const raw = text === null ? "null" : text.toString();
        if (from === undefined || to === undefined) {
            this.value += raw;
            return this;
        }
        StringBuilder.checkRange(from, to, raw.length);
        this.value += raw.substring(from, to);
        return this;
    }

    private static checkRange(start: number, end: number, length: number): void {
        if (start < 0 || start > end || end > length) {
            throw new IndexOutOfBoundsException(`start ${start}, end ${end}, length ${length}`);
        }
    }

    public appendChar(ch: string): StringBuilder {
        if (!ch || ch.length === 0) {
            return this;
        }
        this.value += ch.charAt(0);
        return this;
    }

    public toString(): string {
        return this.value;
    }
}
