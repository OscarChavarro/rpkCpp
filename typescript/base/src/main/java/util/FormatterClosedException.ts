import { IllegalStateException } from "../lang/IllegalStateException.js";

/** `java.util.FormatterClosedException`. */
export class FormatterClosedException extends IllegalStateException {
    public constructor() {
        super();
        this.name = "FormatterClosedException";
    }
}
