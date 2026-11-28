import { RuntimeException } from "../lang/RuntimeException.js";
import { Throwable } from "../lang/Throwable.js";

/** Java's `java.util.ConcurrentModificationException`. */
export class ConcurrentModificationException extends RuntimeException {
    public constructor(message?: string, cause?: Throwable) {
        super(message, cause);
        this.name = "ConcurrentModificationException";
    }
}
