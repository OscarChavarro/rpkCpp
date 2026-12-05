import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { OutputStream } from "./OutputStream.js";

/**
TypeScript port of `java.io.ByteArrayOutputStream`: the written bytes are kept
in a buffer that grows as needed.
*/
export class ByteArrayOutputStream extends OutputStream {
    // The protected fields of Java's class: the buffer and the number of
    // bytes written in it.
    protected buf: Uint8Array;
    protected count = 0;

    public constructor(initialSize = 32) {
        super();
        if (!Number.isInteger(initialSize) || initialSize < 0)
            throw new IllegalArgumentException("Negative initial size: " + initialSize);
        this.buf = new Uint8Array(initialSize);
    }

    public override write(value: number): void {
        this.ensureCapacity(this.count + 1);
        this.buf[this.count++] = value & 0xff;
    }
    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        OutputStream.requireRange(buffer, offset, length);
        this.ensureCapacity(this.count + length);
        this.buf.set(buffer.subarray(offset, offset + length), this.count);
        this.count += length;
    }
    public size(): number {
        return this.count;
    }
    public reset(): void {
        this.count = 0;
    }
    public toByteArray(): Uint8Array {
        return this.buf.slice(0, this.count);
    }
    public override toString(encoding = "utf-8"): string {
        return new TextDecoder(encoding).decode(this.buf.subarray(0, this.count));
    }
    public writeTo(output: OutputStream): void {
        output.writeBytes(this.buf, 0, this.count);
    }

    private ensureCapacity(required: number): void {
        if (required <= this.buf.length) return;
        const capacity = globalThis.Math.max(required, globalThis.Math.max(1, this.buf.length * 2));
        const replacement = new Uint8Array(capacity);
        replacement.set(this.buf.subarray(0, this.count));
        this.buf = replacement;
    }
}
