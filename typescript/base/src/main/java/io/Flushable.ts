/**
TypeScript port of `java.io.Flushable`. A class that implements it in Java also
declares the static marker

    public static readonly [FLUSHABLE] = true;

(see `Closeable`). `isFlushable` stands for `instanceof Flushable`.
*/
export interface Flushable {
    /** @throws IOException when the operation fails */
    flush(): void;
}

export const FLUSHABLE: unique symbol = Symbol("java.io.Flushable");

/** @return true if the class of `value` implements Java's `Flushable` */
export function isFlushable(value: object): value is Flushable {
    return (value.constructor as unknown as Record<symbol, unknown>)[FLUSHABLE] === true;
}
