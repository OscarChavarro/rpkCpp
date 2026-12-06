import type { PersistenceLabel } from "./PersistenceLabel.js";

/**
The class of the entity a label describes, or its qualified name.
*/
export type PersistenceLabelType = (abstract new (...args: never[]) => unknown) | string;

/**
Port of `vsdk.toolkit.io.PersistenceElement`.

A positioned channel of typed data, bound to one source or destination of
bytes: a file, a stream, a memory buffer or a remote resource. Persistence
classes (readers and writers of file formats) use an instance of it to read
and write numbers and texts in their binary encodings, instead of working on
`java.io` streams directly.

Because it is an interface, a persistence class does not depend on where the
bytes are: `FilePersistenceElement` reads and writes `java.io` streams and
memory buffers (and, in `@vitral/fs`, local files), and other
implementations can wrap it, for example to monitor which data types are
read at which positions.

The methods name the width and the byte order of the data they read or
write. A read that finds the end of the data before its last byte throws
`EOFException`; other failures throw `IOException`. 64-bit integers are
`bigint`; every other number is a `number`.

Labels are hints given by persistence classes about the meaning of the data
between a call to `startLabel` and its `endLabel`. Implementations that have
no use for them return `PersistenceLabel.NONE` and ignore `endLabel`, so
persistence classes can always give them. Java gives these two methods a
default body; a TypeScript interface can not, so every implementation
writes them.
*/
export interface PersistenceElement {
    /** True when `seek`, `position` and `length` are available. */
    isSeekable(): boolean;
    /** The offset, from the start of the data, of the next byte. */
    position(): number;
    /** Moves to an offset from the start of the data (as C's `fseek`). */
    seek(position: number): void;
    /** Advances over the next bytes without interpreting them. */
    skip(count: number): void;
    /** The size of the data in bytes, or -1 when it is not known. */
    length(): number;

    readInt8(): number;
    readUInt8(): number;
    readInt16LE(): number;
    readInt16BE(): number;
    readUInt16LE(): number;
    readUInt16BE(): number;
    readInt32LE(): number;
    readInt32BE(): number;
    readUInt32LE(): number;
    readUInt32BE(): number;
    readInt64LE(): bigint;
    readInt64BE(): bigint;
    readFloat32LE(): number;
    readFloat32BE(): number;
    readFloat64LE(): number;
    readFloat64BE(): number;
    /** A byte: false when it is zero. */
    readBoolean(): boolean;
    readBytes(buffer: Uint8Array, offset: number, length: number): void;
    /**
    Reads exactly `size` bytes and returns them as text, each byte as the
    character of its ISO-8859-1 code, up to the first null character.
    */
    readFixedSizeAsciiString(size: number): string;
    /** A text ended by a null character, each byte as an ISO-8859-1 code. */
    readAsciiString(): string;
    /** A UTF-8 text ended by a null character. */
    readUtf8String(): string;
    /** The bytes up to the next '\n', without the '\r's (ISO-8859-1). */
    readAsciiLine(): string;
    /** The bytes up to the next '\n', without the '\r's (UTF-8). */
    readUtf8Line(): string;
    /** The bytes up to the next of the separators; the separator is dropped. */
    readAsciiToken(separators: Uint8Array): string;

    writeInt8(value: number): void;
    writeInt16LE(value: number): void;
    writeInt16BE(value: number): void;
    writeInt32LE(value: number): void;
    writeInt32BE(value: number): void;
    writeInt64LE(value: bigint): void;
    writeInt64BE(value: bigint): void;
    writeFloat32LE(value: number): void;
    writeFloat32BE(value: number): void;
    writeFloat64LE(value: number): void;
    writeFloat64BE(value: number): void;
    writeBoolean(value: boolean): void;
    writeBytes(buffer: Uint8Array, offset: number, length: number): void;
    /** The UTF-8 encoding of the text and a null character. */
    writeAsciiString(text: string | null): void;
    /** The UTF-8 encoding of the text and a null character. */
    writeUtf8String(text: string | null): void;
    /** The UTF-8 encoding of the text and a '\n'. */
    writeAsciiLine(text: string | null): void;
    /** The UTF-8 encoding of the text and a '\n'. */
    writeUtf8Line(text: string | null): void;
    flush(): void;

    /**
    Starts a label over the data read or written until its `endLabel`.
    @param type the class of the entity the data describe, or its name
    @param name the role of the data in that entity, such as "position"
    */
    startLabel(type: PersistenceLabelType, name: string): PersistenceLabel;
    /** Ends a label given by `startLabel`, and the ones started after it. */
    endLabel(label: PersistenceLabel): void;

    close(): void;
}
