import type { AutoCloseable } from "../lang/AutoCloseable.js";

/**
TypeScript port of `java.io.Closeable`. TypeScript interfaces leave nothing at
run time, so a class that implements `Closeable` in Java also declares the
static marker

    public static readonly [CLOSEABLE] = true;

which its subclasses inherit, as they inherit the Java interface.
`isCloseable` stands for `instanceof Closeable`.
*/
export interface Closeable extends AutoCloseable {
    /** @throws IOException when the operation fails */
    close(): void;
}

export const CLOSEABLE: unique symbol = Symbol("java.io.Closeable");

/** @return true if the class of `value` implements Java's `Closeable` */
export function isCloseable(value: object): value is Closeable {
    return (value.constructor as unknown as Record<symbol, unknown>)[CLOSEABLE] === true;
}
