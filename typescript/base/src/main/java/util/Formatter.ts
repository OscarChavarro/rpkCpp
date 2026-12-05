import { CLOSEABLE, type Closeable, isCloseable } from "../io/Closeable.js";
import { FLUSHABLE, type Flushable, isFlushable } from "../io/Flushable.js";
import { IOException } from "../io/IOException.js";
import { OutputStream } from "../io/OutputStream.js";
import { PrintStream } from "../io/PrintStream.js";
import type { Appendable } from "../lang/Appendable.js";
import { NullPointerException } from "../lang/NullPointerException.js";
import type { String as JavaString } from "../lang/String.js";
import { StringBuilder } from "../lang/StringBuilder.js";
import { _CFormatter } from "./_CFormatter.js";
import { FormatterClosedException } from "./FormatterClosedException.js";

/** Buffered text over a byte stream: the `BufferedWriter` used by the JDK. */
class StreamAppendable implements Appendable, Closeable, Flushable {
    public static readonly [CLOSEABLE] = true;
    public static readonly [FLUSHABLE] = true;
    private static readonly BUFFER_SIZE = 8192;

    private readonly stream: OutputStream;
    private readonly buffer = new StringBuilder();

    public constructor(stream: OutputStream) {
        this.stream = stream;
    }

    private writeBuffer(): void {
        const text = this.buffer.toString();
        this.buffer.setLength(0);
        if (text.length > 0) {
            const bytes = new TextEncoder().encode(text);
            this.stream.writeBytes(bytes, 0, bytes.length);
        }
    }

    public append(text: JavaString | string | null, start?: number, end?: number): StreamAppendable {
        if (start === undefined || end === undefined) {
            this.buffer.append(text);
        } else {
            this.buffer.append(text, start, end);
        }
        if (this.buffer.length() >= StreamAppendable.BUFFER_SIZE) {
            this.writeBuffer();
        }
        return this;
    }

    public flush(): void {
        this.writeBuffer();
        this.stream.flush();
    }

    public close(): void {
        try {
            this.flush();
        } finally {
            this.stream.close();
        }
    }
}

/**
TypeScript port of `java.util.Formatter`, with the formats of C `printf`. As in
Java, all the operations but `close` and `ioException` throw
`FormatterClosedException` after `close`, and a failure of the destination is
not thrown: `ioException` gives it.
*/
export class Formatter implements Closeable, Flushable {
    public static readonly [CLOSEABLE] = true;
    public static readonly [FLUSHABLE] = true;

    private destination: Appendable | null;
    private lastException: IOException | null = null;

    /**
    Java's constructors, chosen by the class of the destination:
    - none, or null: formats to a new `StringBuilder`.
    - a `PrintStream` or any other `Appendable`: the text goes to it directly.
    - any other `OutputStream`: the text is written to it by `flush` and
      `close`, or when there is much of it.
    */
    public constructor(destination: Appendable | OutputStream | null = null) {
        if (destination === null) {
            this.destination = new StringBuilder();
        } else if (destination instanceof OutputStream && !(destination instanceof PrintStream)) {
            this.destination = new StreamAppendable(destination);
        } else {
            this.destination = destination;
        }
    }

    private requireOpen(): Appendable {
        if (this.destination === null) {
            throw new FormatterClosedException();
        }
        return this.destination;
    }

    /** Runs an operation over the destination, recording its `IOException`. */
    private attempt(operation: () => void): void {
        try {
            operation();
        } catch (error) {
            if (!(error instanceof IOException)) {
                throw error;
            }
            this.lastException = error;
        }
    }

    public format(formatText: string, ...args: unknown[]): Formatter {
        const destination = this.requireOpen();
        if (formatText === null || formatText === undefined) {
            throw new NullPointerException();
        }
        const text = _CFormatter.toString(formatText, args);
        this.attempt(() => destination.append(text));
        return this;
    }

    /** @return the destination of the text */
    public out(): Appendable {
        return this.requireOpen();
    }

    /** @return the result of `toString` on the destination: its text, when it is a `StringBuilder` */
    public toString(): string {
        return this.requireOpen().toString();
    }

    public flush(): void {
        const destination = this.requireOpen();
        if (isFlushable(destination)) {
            this.attempt(() => destination.flush());
        }
    }

    /** Closes also the destination, when it is `Closeable`. */
    public close(): void {
        const destination = this.destination;
        if (destination === null) {
            return;
        }
        this.destination = null;
        if (isCloseable(destination)) {
            this.attempt(() => destination.close());
        }
    }

    /** @return the last exception thrown by the destination, or null */
    public ioException(): IOException | null {
        return this.lastException;
    }
}
