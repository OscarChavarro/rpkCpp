import * as fs from "node:fs";
import { FileDescriptor } from "@vitral/base/java/io/FileDescriptor";
import { IOException } from "@vitral/base/java/io/IOException";

/**
The handle of a file opened by `FileInputStream`, `FileOutputStream` or
`RandomAccessFile`, and its operations (internal to them and to their
channel).

It keeps the byte position of the file, because Node can not query nor move
the position of a descriptor: the reads and writes of a regular file give it
explicitly. The other files (pipes, terminals, devices) have no position, and
are read and written in sequence.
*/
export class _FileDescriptorImpl extends FileDescriptor {
    private descriptor: number | undefined;
    private regular = false;
    private currentPosition = 0;

    /** Takes a descriptor that was just opened, at the given position. */
    public set(descriptor: number, position = 0): void {
        this.descriptor = descriptor;
        this.regular = fs.fstatSync(descriptor).isFile();
        this.currentPosition = position;
        this.open = true;
    }

    /** @throws IOException when the file is not open */
    public requireOpen(): number {
        if (this.descriptor === undefined) {
            throw new IOException("Stream Closed");
        }
        return this.descriptor;
    }

    /** @return the number of bytes read, 0 at the end of the file */
    public read(buffer: Uint8Array, offset: number, length: number): number {
        const descriptor = this.requireOpen();
        const count = _FileDescriptorImpl.attempt(() =>
            fs.readSync(descriptor, buffer, offset, length, this.regular ? this.currentPosition : null),
        );
        this.currentPosition += count;
        return count;
    }

    /** Writes all the bytes. */
    public write(buffer: Uint8Array, offset: number, length: number): void {
        const descriptor = this.requireOpen();
        let written = 0;
        while (written < length) {
            const count = _FileDescriptorImpl.attempt(() =>
                fs.writeSync(
                    descriptor,
                    buffer,
                    offset + written,
                    length - written,
                    this.regular ? this.currentPosition : null,
                ),
            );
            written += count;
            this.currentPosition += count;
        }
    }

    public position(): number {
        this.requireOpen();
        this.requireRegular();
        return this.currentPosition;
    }

    /** Moves to the byte `newPosition`, which may be past the end. */
    public seek(newPosition: number): void {
        this.requireOpen();
        this.requireRegular();
        this.currentPosition = newPosition;
    }

    public size(): number {
        const descriptor = this.requireOpen();
        return _FileDescriptorImpl.attempt(() => fs.fstatSync(descriptor).size);
    }

    /** @return the bytes between the position and the end (0 when there is no position) */
    public remaining(): number {
        return this.size() - (this.regular ? this.currentPosition : 0);
    }

    public truncate(newLength: number): void {
        const descriptor = this.requireOpen();
        _FileDescriptorImpl.attempt(() => fs.ftruncateSync(descriptor, newLength));
    }

    public close(): void {
        const descriptor = this.descriptor;
        if (descriptor === undefined) {
            return;
        }
        this.descriptor = undefined;
        this.open = false;
        _FileDescriptorImpl.attempt(() => fs.closeSync(descriptor));
    }

    private requireRegular(): void {
        if (!this.regular) {
            throw new IOException("Illegal seek");
        }
    }

    /** Java's native methods report the errors of the system as `IOException`. */
    private static attempt<T>(operation: () => T): T {
        try {
            return operation();
        } catch (error) {
            throw new IOException(error instanceof Error ? error.message : String(error));
        }
    }
}
