import type { String } from "./String.js";

/**
TypeScript port of `java.lang.Appendable`, with strings as the only
`CharSequence`. A Java `char` is a string of one character here, so the first
form also stands for `append(char)`. As in Java, a null text is appended as
"null". The operations throw `IOException` when they fail.
*/
export interface Appendable {
    append(text: String | string | null): Appendable;

    /**
    Appends the characters of `text` from `start` to `end` (not included).
    @throws IndexOutOfBoundsException when they are not in the text
    */
    append(text: String | string | null, start: number, end: number): Appendable;
}
