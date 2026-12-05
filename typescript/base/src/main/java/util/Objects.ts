import { IndexOutOfBoundsException } from "../lang/IndexOutOfBoundsException.js";
import { NullPointerException } from "../lang/NullPointerException.js";

/**
Subset of `java.util.Objects` needed by ported classes: the equality of the
collections, and the null and range checks whose behavior and messages are part of a
contract.
*/
export class Objects {
    private constructor() {}

    /**
    `Objects.equals(Object, Object)`: the same value or reference (`NaN`
    equals `NaN`, as boxed Java numbers do), or `a.equals(b)` for the objects
    that have `equals`.
    */
    public static equals(a: unknown, b: unknown): boolean {
        if (a === b || (typeof a === "number" && typeof b === "number" && Number.isNaN(a) && Number.isNaN(b))) {
            return true;
        }
        return (
            a !== null &&
            typeof a === "object" &&
            "equals" in a &&
            typeof (a as { equals?: unknown }).equals === "function" &&
            (a as { equals(other: unknown): boolean }).equals(b)
        );
    }

    /**
    `Objects.requireNonNull(T)` and `Objects.requireNonNull(T, String)`:
    returns the given reference, or throws `NullPointerException` with the
    given message when it is `null`.
    */
    public static requireNonNull<T>(obj: T | null | undefined, message?: string): T {
        if (obj === null || obj === undefined) {
            throw new NullPointerException(message);
        }
        return obj;
    }

    /**
    `Objects.checkFromIndexSize(int, int, int)`: checks that the range from
    `fromIndex`, of `size` elements, is inside an array of `length` elements.
    @return `fromIndex`
    */
    public static checkFromIndexSize(fromIndex: number, size: number, length: number): number {
        if (fromIndex < 0 || size < 0 || fromIndex > length - size) {
            throw new IndexOutOfBoundsException(
                `Range [${fromIndex}, ${fromIndex} + ${size}) out of bounds for length ${length}`,
            );
        }
        return fromIndex;
    }
}
