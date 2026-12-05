import { IndexOutOfBoundsException } from "./IndexOutOfBoundsException.js";

/** `java.lang.StringIndexOutOfBoundsException`. */
export class StringIndexOutOfBoundsException extends IndexOutOfBoundsException {
    public constructor(message?: string) {
        super(message);
        this.name = "StringIndexOutOfBoundsException";
    }
}
