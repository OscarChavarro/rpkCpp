import type { Appendable } from "../lang/Appendable.js";
import type { String as JavaString } from "../lang/String.js";
import { StringIndexOutOfBoundsException } from "../lang/StringIndexOutOfBoundsException.js";
import { _CFormatter } from "../util/_CFormatter.js";
import { IOException } from "./IOException.js";
import { OutputStream } from "./OutputStream.js";

/**
TypeScript port of `java.io.PrintStream`. As in Java, it never throws
`IOException`: a failed write, flush or close of the wrapped stream is
recorded, and `checkError` reports it.
*/
export class PrintStream extends OutputStream implements Appendable {
    private static readonly NEW_LINE = 10;

    private stream: OutputStream | null;
    private readonly autoFlush: boolean;
    private trouble: boolean;

    /**
    @param stream
    @param autoFlush as Java: when true, the stream is flushed after each
    `println` and each `printf`
    */
    public constructor(stream: OutputStream | null, autoFlush = false) {
        super();
        this.stream = stream;
        this.autoFlush = autoFlush;
        this.trouble = false;
    }

    private static writeText(stream: OutputStream | null, text: string | null): void {
        if (stream === null || text === null || text.length === 0) {
            return;
        }

        const bytes = new TextEncoder().encode(text);
        stream.writeBytes(bytes, 0, bytes.length);
    }

    /** Runs an operation over the wrapped stream, recording its `IOException`. */
    private attempt(operation: () => void): void {
        try {
            operation();
        } catch (error) {
            if (!(error instanceof IOException)) {
                throw error;
            }
            this.trouble = true;
        }
    }

    public override write(value: number): void {
        const stream = this.stream;
        if (stream === null) {
            return;
        }
        this.attempt(() => {
            stream.write(value);
            if (this.autoFlush && value === PrintStream.NEW_LINE) {
                stream.flush();
            }
        });
    }

    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        const stream = this.stream;
        if (stream === null) {
            return;
        }
        this.attempt(() => {
            stream.writeBytes(buffer, offset, length);
            if (this.autoFlush) {
                stream.flush();
            }
        });
    }

    public printf(formatText: string, ...args: unknown[]): PrintStream {
        const stream = this.stream;
        if (stream === null || formatText === undefined || formatText === null) {
            return this;
        }
        this.attempt(() => {
            PrintStream.writeText(stream, _CFormatter.toString(formatText, args));
            if (this.autoFlush) {
                stream.flush();
            }
        });
        return this;
    }

    /**
    Java's `append(CharSequence)`, `append(char)` and
    `append(CharSequence, int, int)`: prints the text, or its characters from
    `start` to `end` (not included).
    @throws IndexOutOfBoundsException when they are not in the text
    */
    public append(text: JavaString | string | null): PrintStream;
    public append(text: JavaString | string | null, start: number, end: number): PrintStream;
    public append(text: JavaString | string | null, start?: number, end?: number): PrintStream {
        const raw = text === null ? "null" : text.toString();
        if (start === undefined || end === undefined) {
            this.print(raw);
            return this;
        }
        if (start < 0 || start > end || end > raw.length) {
            throw new StringIndexOutOfBoundsException(`begin ${start}, end ${end}, length ${raw.length}`);
        }
        this.print(raw.substring(start, end));
        return this;
    }

    public print(text: string): void {
        this.attempt(() => PrintStream.writeText(this.stream, text));
    }

    public println(text?: string): void {
        const stream = this.stream;
        if (stream === null) {
            return;
        }
        this.attempt(() => {
            if (text !== undefined) {
                PrintStream.writeText(stream, text);
            }
            stream.write(PrintStream.NEW_LINE);
            if (this.autoFlush) {
                stream.flush();
            }
        });
    }

    public override flush(): void {
        const stream = this.stream;
        if (stream === null) {
            return;
        }
        this.attempt(() => stream.flush());
    }

    /** Closes the wrapped stream. */
    public override close(): void {
        const stream = this.stream;
        if (stream === null) {
            return;
        }
        this.attempt(() => stream.close());
        this.stream = null;
    }

    /**
    As Java: flushes the stream when it is open and tells whether any
    operation on it failed.
    */
    public checkError(): boolean {
        this.flush();
        return this.trouble;
    }
}
