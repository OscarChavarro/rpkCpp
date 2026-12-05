import { IndexOutOfBoundsException } from "../lang/IndexOutOfBoundsException.js";
import { CLOSEABLE, type Closeable } from "./Closeable.js";
import { EOFException } from "./EOFException.js";
import { IOException } from "./IOException.js";

/**
 * Synchronous counterpart of Java's InputStream. Java byte streams return an
 * unsigned byte (0..255) or -1 at EOF.
 */
export abstract class InputStream implements Closeable {
    // Java `implements Closeable`, as a run-time marker
    public static readonly [CLOSEABLE] = true;

    public abstract read(): number;

    public readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        if (length === 0) return 0;
        const first = this.read();
        if (first < 0) return -1;
        buffer[offset] = first;
        let count = 1;
        while (count < length) {
            const value = this.read();
            if (value < 0) break;
            buffer[offset + count] = value;
            count++;
        }
        return count;
    }

    public skip(count: number): number {
        if (count <= 0) return 0;
        const scratch = new Uint8Array(globalThis.Math.min(2_048, count));
        let skipped = 0;
        while (skipped < count) {
            const read = this.readBytes(scratch, 0, globalThis.Math.min(scratch.length, count - skipped));
            if (read < 0) break;
            skipped += read;
        }
        return skipped;
    }

    /**
    `InputStream.readAllBytes()` (Java 9): every remaining byte, up to the end
    of the stream, in one array.
    */
    public readAllBytes(): Uint8Array {
        const chunks: Uint8Array[] = [];
        let total = 0;
        for (;;) {
            const chunk = new Uint8Array(8_192);
            const read = this.readBytes(chunk, 0, chunk.length);
            if (read < 0) break;
            chunks.push(read === chunk.length ? chunk : chunk.subarray(0, read));
            total += read;
        }
        const out = new Uint8Array(total);
        let offset = 0;
        for (const chunk of chunks) {
            out.set(chunk, offset);
            offset += chunk.length;
        }
        return out;
    }

    /**
    `InputStream.readNBytes(int)` (Java 11): up to the given number of bytes,
    fewer only when the stream ends first.
    */
    public readNBytes(count: number): Uint8Array {
        const out = new Uint8Array(count);
        let offset = 0;
        while (offset < count) {
            const read = this.readBytes(out, offset, count - offset);
            if (read < 0) break;
            offset += read;
        }
        return offset === count ? out : out.slice(0, offset);
    }

    /**
    `InputStream.skipNBytes(long)` (Java 12): skips exactly the given number
    of bytes, or throws EOFException when the stream ends first.
    */
    public skipNBytes(count: number): void {
        if (count > 0 && this.readNBytes(count).length < count) {
            throw new EOFException();
        }
    }

    public available(): number {
        return 0;
    }
    public close(): void {
        /* Java InputStream.close is a no-op by default. */
    }
    public mark(_readLimit: number): void {
        /* unsupported marks are ignored by Java. */
    }
    public reset(): void {
        throw new IOException("mark/reset not supported");
    }
    public markSupported(): boolean {
        return false;
    }
    public dispose(): void {
        this.close();
    }

    public static requireRange(buffer: Uint8Array, offset: number, length: number): void {
        if (
            !Number.isInteger(offset) ||
            !Number.isInteger(length) ||
            offset < 0 ||
            length < 0 ||
            offset > buffer.length - length
        ) {
            // Java's Objects.checkFromIndexSize
            throw new IndexOutOfBoundsException(
                "Range [" + offset + ", " + offset + " + " + length + ") out of bounds for length " + buffer.length,
            );
        }
    }
}
