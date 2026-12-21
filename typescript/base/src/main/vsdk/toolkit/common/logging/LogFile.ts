import { OutputStream } from "../../../../java/io/OutputStream.js";

/**
Port of Java's `vsdk.toolkit.common.logging.LogFile`: a text that a program
writes piece by piece while it runs (a trace, a debug log), in a file or in
any other output stream. A log never stops the program: when a write fails
the log closes itself and writes nothing more. Logger writes its reports into
one when it is given one with Logger.setOutput; by default they go to
`console.error`.

TypeScript port note: this runtime has no file system, so `open` with a file
name returns false; the application gives the log an `OutputStream` instead.
*/
export class LogFile {
    private stream: OutputStream | null = null;
    private static readonly encoder = new TextEncoder();

    /**
    With a file name: creates (or truncates) the file, which this runtime can
    not do (false). With a stream: writes into it from now on, and closes it
    when the log is closed (false for null). Either way, closes what the log
    had open before.
    */
    public open(target: string | OutputStream | null): boolean {
        this.close();
        this.stream = target instanceof OutputStream ? target : null;
        return this.stream !== null;
    }

    public isOpen(): boolean {
        return this.stream !== null;
    }

    /** Appends the text, in UTF-8 (nothing when the log is not open). */
    public write(text: string | null): void {
        if (this.stream === null || text === null || text.length === 0) return;
        try {
            this.stream.writeBytes(LogFile.encoder.encode(text));
            this.stream.flush();
        } catch {
            this.close();
        }
    }

    public close(): void {
        if (this.stream === null) return;
        const closing = this.stream;
        this.stream = null;
        try {
            closing.close();
        } catch {
            // The log is closed anyway: nothing more is written to it
        }
    }
}
