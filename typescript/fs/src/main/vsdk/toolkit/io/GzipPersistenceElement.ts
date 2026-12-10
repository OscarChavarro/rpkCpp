import * as zlib from "node:zlib";
import { EOFException } from "@vitral/base/java/io/EOFException";
import { IOException } from "@vitral/base/java/io/IOException";
import { InputStream } from "@vitral/base/java/io/InputStream";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { FilePersistenceElement } from "./FilePersistenceElement.js";

/**
A `PersistenceElement` that reads the inflated bytes of a gzip stream (RFC
1952), given by another element. It decorates a source, so a reader of a
file format reads plain bytes whether the file was compressed or not (as
Java's `java.util.zip.GZIPInputStream` over an `InputStream`). Streams of
several gzip members give their bytes one after the other.

It only reads, and can not seek. A corrupt or truncated stream ends the
bytes where the problem is found (as the end of the data would), and
`getProblem` tells it: a reader should check it when it finds the end.

Java port note: the C++ port inflates with zlib, when VITRAL is built with
it; here the inflation is the JDK's `GZIPInputStream`, always available.

TypeScript port note: the inflation is Node's zlib, so this class is in
`@vitral/fs`. It inflates the whole stream on the first read. A truncated
stream gives the bytes inflated up to its end, as in Java; a corrupt one
gives none, where Java gives the bytes before the corrupt block.
*/
export class GzipPersistenceElement extends FilePersistenceElement {
    private readonly inflater: _InflatedInputStream;

    private constructor(inflater: _InflatedInputStream) {
        super(inflater);
        this.inflater = inflater;
    }

    /**
    @return empty while the stream is sound; else why the bytes ended
    before the end of the gzip stream (corrupt or truncated data)
    */
    public getProblem(): string {
        return this.inflater.getProblem();
    }

    /**
    @return true when this build of VITRAL can inflate gzip streams
    */
    public static isAvailable(): boolean {
        return true;
    }

    /**
    @param source a seekable element, at the start of the data to check
    @return true when the next bytes are the gzip magic number (0x1f 0x8b);
    the position of the source does not change
    */
    public static startsWithGzipMagic(source: PersistenceElement | null): boolean {
        if (source === null) {
            return false;
        }
        let here: number;
        try {
            here = source.position();
        } catch (caught) {
            if (caught instanceof IOException) {
                return false;
            }
            throw caught;
        }
        let magic: boolean;
        try {
            const first = source.readUInt8();
            const second = source.readUInt8();
            magic = first === 0x1f && second === 0x8b;
        } catch (caught) {
            if (!(caught instanceof IOException)) {
                throw caught;
            }
            magic = false;
        }
        try {
            source.seek(here);
        } catch (caught) {
            if (caught instanceof IOException) {
                return false;
            }
            throw caught;
        }
        return magic;
    }

    /**
    @param compressed the element of the gzip stream, which the new element
    owns: closing the new element closes it
    @return an element reading the inflated bytes; null for a null source
    */
    public static of(compressed: PersistenceElement | null): GzipPersistenceElement | null {
        if (compressed === null) {
            return null;
        }
        return new GzipPersistenceElement(new _InflatedInputStream(compressed));
    }
}

/**
The inflated bytes of the gzip stream of a `PersistenceElement`, as an
`InputStream`.
*/
class _InflatedInputStream extends InputStream {
    private static readonly CHUNK = 65536;
    private readonly source: PersistenceElement;
    private data: Uint8Array | null;
    private offset: number;
    private problem: string;

    public constructor(source: PersistenceElement) {
        super();
        this.source = source;
        this.data = null;
        this.offset = 0;
        this.problem = "";
    }

    public getProblem(): string {
        return this.problem;
    }

    public override read(): number {
        const one = new Uint8Array(1);
        const count = this.readBytes(one, 0, 1);
        return count <= 0 ? -1 : one[0]!;
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        if (length === 0) {
            return 0;
        }
        const data = this.inflated();
        if (this.offset >= data.length) {
            return -1;
        }
        const count = Math.min(length, data.length - this.offset);
        buffer.set(data.subarray(this.offset, this.offset + count), offset);
        this.offset += count;
        return count;
    }

    public override close(): void {
        this.source.close();
    }

    /** Every byte of the source, up to its end */
    private compressedBytes(): Uint8Array {
        if (this.source.isSeekable()) {
            const bytes = new Uint8Array(Math.max(0, this.source.length() - this.source.position()));
            this.source.readBytes(bytes, 0, bytes.length);
            return bytes;
        }
        const chunks: Uint8Array[] = [];
        let total = 0;
        let ended = false;
        while (!ended) {
            const chunk = new Uint8Array(_InflatedInputStream.CHUNK);
            let count = 0;
            try {
                while (count < chunk.length) {
                    chunk[count] = this.source.readUInt8();
                    count++;
                }
            } catch (caught) {
                if (!(caught instanceof EOFException)) {
                    throw caught;
                }
                ended = true;
            }
            chunks.push(chunk.subarray(0, count));
            total += count;
        }
        const bytes = new Uint8Array(total);
        let at = 0;
        for (const chunk of chunks) {
            bytes.set(chunk, at);
            at += chunk.length;
        }
        return bytes;
    }

    /**
    The inflated bytes, read and inflated on the first call. The problems
    are in the words of the C++ port, as in Java.
    */
    private inflated(): Uint8Array {
        if (this.data !== null) {
            return this.data;
        }
        let compressed: Uint8Array;
        try {
            compressed = this.compressedBytes();
        } catch (caught) {
            if (!(caught instanceof IOException)) {
                throw caught;
            }
            this.problem = caught.getMessage() ?? "IOException";
            this.data = new Uint8Array(0);
            return this.data;
        }
        // The member header, as GZIPInputStream checks it
        if (compressed.length < 10 && (compressed.length < 2 || (compressed[0] === 0x1f && compressed[1] === 0x8b))) {
            if (compressed.length >= 3 && compressed[2] !== 8) {
                this.problem = "Corrupt gzip stream (Unsupported compression method)";
            } else {
                this.problem = "The gzip stream ends before its last block";
            }
            this.data = new Uint8Array(0);
            return this.data;
        }
        if (compressed[0] !== 0x1f || compressed[1] !== 0x8b) {
            this.problem = "Corrupt gzip stream (Not in GZIP format)";
            this.data = new Uint8Array(0);
            return this.data;
        }
        if (compressed[2] !== 8) {
            this.problem = "Corrupt gzip stream (Unsupported compression method)";
            this.data = new Uint8Array(0);
            return this.data;
        }
        try {
            this.data = zlib.gunzipSync(compressed);
        } catch (caught) {
            const code = (caught as { code?: unknown }).code;
            if (code === "Z_BUF_ERROR") {
                // Truncated: the bytes inflated up to the end of the input
                this.problem = "The gzip stream ends before its last block";
                try {
                    this.data = zlib.gunzipSync(compressed, { finishFlush: zlib.constants.Z_SYNC_FLUSH });
                } catch {
                    this.data = new Uint8Array(0);
                }
            } else {
                const message = caught instanceof Error && caught.message.length > 0 ? caught.message : "ZipException";
                this.problem = "Corrupt gzip stream (" + message + ")";
                this.data = new Uint8Array(0);
            }
        }
        return this.data;
    }
}
