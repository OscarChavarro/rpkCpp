import { IllegalArgumentException } from "./IllegalArgumentException.js";
import { NullPointerException } from "./NullPointerException.js";

/**
The table of `java.lang.System.getProperty` and `setProperty`.

There is no JVM here, so it starts empty: a property is set only by
`System.setProperty`. Each worker has its own table.
*/
const properties = new Map<string, string>();

/** Java's `System.checkKey`. */
function checkKey(name: string | null): asserts name is string {
    if (name === null || name === undefined) {
        throw new NullPointerException("key can't be null");
    }
    if (name.length === 0) {
        throw new IllegalArgumentException("key can't be empty");
    }
}

/** `System.getProperty(name)`: null when the property is not set. */
export function platformGetProperty(name: string): string | null {
    checkKey(name);
    return properties.get(name) ?? null;
}

/** `System.setProperty(name, value)`: gives the previous value, or null when there was none. */
export function platformSetProperty(name: string, value: string): string | null {
    checkKey(name);
    if (value === null || value === undefined) {
        throw new NullPointerException();
    }
    const previous = properties.get(name) ?? null;
    properties.set(name, value);
    return previous;
}
