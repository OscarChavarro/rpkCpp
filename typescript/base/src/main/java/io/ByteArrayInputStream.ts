import { InputStream } from "./InputStream.js";

/**
TypeScript port of `java.io.ByteArrayInputStream`. As in Java, the stream
reads the given array without copying it.
*/
export class ByteArrayInputStream extends InputStream {
    // The protected fields of Java's class: the bytes, the index of the next
    // byte, one past the last byte that can be read, and the marked index
    // (Java's `mark`, renamed because a class can not have a field and a
    // method of the same name).
    protected readonly buf: Uint8Array;
    protected pos: number;
    protected readonly count: number;
    protected markedPosition: number;

    public constructor(buffer: Uint8Array, offset = 0, length = buffer.length - offset) {
        super();
        InputStream.requireRange(buffer, offset, length);
        this.buf = buffer;
        this.pos = offset;
        this.markedPosition = offset;
        this.count = offset + length;
    }

    public override read(): number {
        return this.pos >= this.count ? -1 : (this.buf[this.pos++] ?? -1);
    }
    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        const available = this.count - this.pos;
        if (available <= 0) return -1;
        const amount = globalThis.Math.min(length, available);
        if (amount === 0) return 0;
        buffer.set(this.buf.subarray(this.pos, this.pos + amount), offset);
        this.pos += amount;
        return amount;
    }
    public override skip(count: number): number {
        const amount = globalThis.Math.min(globalThis.Math.max(0, count), this.count - this.pos);
        this.pos += amount;
        return amount;
    }
    public override available(): number {
        return this.count - this.pos;
    }
    public override mark(_readLimit: number): void {
        this.markedPosition = this.pos;
    }
    public override reset(): void {
        this.pos = this.markedPosition;
    }
    public override markSupported(): boolean {
        return true;
    }
}
