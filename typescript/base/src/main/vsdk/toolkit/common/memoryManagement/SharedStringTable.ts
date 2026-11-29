import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import type { ArrayAllocator } from "./ArrayAllocator.js";

/** What a `SharedStringTable` gives a worker so it can read the same strings */
export interface SharedStringTableDescriptor {
    readonly header: Int32Array;
    readonly offsets: Int32Array;
    readonly bytes: Uint8Array;
}

/** Words of the header of a `SharedStringTable` */
export const SharedStringTableHeader = {
    /** Strings added so far: their ids are 0 to COUNT - 1 */
    COUNT: 0,
    /** Bytes of the UTF-8 encodings used so far */
    BYTES_USED: 1,
    /** Grows each time the arrays are replaced by larger ones */
    LAYOUT_VERSION: 2,
    WORDS: 3,
} as const;

/**
Strings of the records of a `SharedTable` (names, identifiers), kept as one
array of UTF-8 bytes plus the offset where each string starts; a record holds
the id of its string in an `i32` column. With a `SharedArrayAllocator` the
arrays are in shared memory and every worker that attaches the table reads
the same strings. It has no Java counterpart (see `SharedTable`).

The owner adds strings (`add`, or `intern` to reuse the id of an equal
string) while no worker reads the table; workers attach it and read. Names
are not hot data: `get` copies the bytes to the heap before decoding them,
as browsers do not decode views of shared memory.
*/
export class SharedStringTable {
    private static readonly encoder: TextEncoder = new TextEncoder();
    private static readonly decoder: TextDecoder = new TextDecoder();

    private readonly header: Int32Array;
    private offsets: Int32Array;
    private bytes: Uint8Array;
    private readonly allocator: ArrayAllocator | null;
    private readonly ids: Map<string, number> = new Map<string, number>();
    private layoutVersion: number;

    /**
    @param allocator where the arrays go (a `SharedArrayAllocator` to share them)
    @param initialStrings strings there is room for at first
    @param initialBytes bytes of their encodings there is room for at first
    */
    public constructor(allocator: ArrayAllocator, initialStrings?: number, initialBytes?: number);
    /** Attaches the arrays of another table: see `attach` */
    public constructor(descriptor: SharedStringTableDescriptor);
    public constructor(
        first: ArrayAllocator | SharedStringTableDescriptor,
        initialStrings: number = 16,
        initialBytes: number = 256,
    ) {
        if ("header" in first && "offsets" in first) {
            this.allocator = null;
            this.header = first.header;
            this.offsets = first.offsets;
            this.bytes = first.bytes;
        } else {
            const allocator = first as ArrayAllocator;
            if (
                !Number.isInteger(initialStrings) ||
                initialStrings < 1 ||
                !Number.isInteger(initialBytes) ||
                initialBytes < 1
            ) {
                throw new IllegalArgumentException("The initial sizes must be positive integers");
            }
            this.allocator = allocator;
            this.header = allocator.allocateInt32(SharedStringTableHeader.WORDS);
            this.offsets = allocator.allocateInt32(initialStrings + 1);
            this.bytes = allocator.allocateUint8(initialBytes);
        }
        this.layoutVersion = this.header[SharedStringTableHeader.LAYOUT_VERSION]!;
    }

    /** @param descriptor what `describe` of the owner gave */
    public static attach(descriptor: SharedStringTableDescriptor): SharedStringTable {
        return new SharedStringTable(descriptor);
    }

    public describe(): SharedStringTableDescriptor {
        return { header: this.header, offsets: this.offsets, bytes: this.bytes };
    }

    /** @return false when the owner replaced the arrays after this table was attached */
    public isCurrent(): boolean {
        return this.header[SharedStringTableHeader.LAYOUT_VERSION] === this.layoutVersion;
    }

    /** @return the number of strings, whose ids are 0 to size() - 1 */
    public size(): number {
        return this.header[SharedStringTableHeader.COUNT]!;
    }

    /** @return the id of a new copy of the string */
    public add(value: string): number {
        if (this.allocator === null) {
            throw new IllegalStateException("An attached string table can not add strings");
        }
        const encoded: Uint8Array = SharedStringTable.encoder.encode(value);
        const id: number = this.size();
        const used: number = this.header[SharedStringTableHeader.BYTES_USED]!;
        this.reserve(id + 1, used + encoded.length);
        this.bytes.set(encoded, used);
        this.offsets[id] = used;
        this.offsets[id + 1] = used + encoded.length;
        this.header[SharedStringTableHeader.BYTES_USED] = used + encoded.length;
        this.header[SharedStringTableHeader.COUNT] = id + 1;
        return id;
    }

    /** @return the id of an equal string added by `intern` before, or of a new one */
    public intern(value: string): number {
        const known: number | undefined = this.ids.get(value);
        if (known !== undefined) {
            return known;
        }
        const id: number = this.add(value);
        this.ids.set(value, id);
        return id;
    }

    /** @return the string of the id */
    public get(id: number): string {
        if (!Number.isInteger(id) || id < 0 || id >= this.size()) {
            throw new IllegalArgumentException("No string " + id + " in the table");
        }
        // slice copies the bytes to an ordinary (heap) buffer
        return SharedStringTable.decoder.decode(this.bytes.slice(this.offsets[id]!, this.offsets[id + 1]!));
    }

    /** Removes every string (the arrays keep their capacity) */
    public clear(): void {
        if (this.allocator === null) {
            throw new IllegalStateException("An attached string table can not be cleared");
        }
        this.bytes.fill(0, 0, this.header[SharedStringTableHeader.BYTES_USED]!);
        this.offsets.fill(0);
        this.ids.clear();
        this.header[SharedStringTableHeader.COUNT] = 0;
        this.header[SharedStringTableHeader.BYTES_USED] = 0;
    }

    private reserve(strings: number, bytes: number): void {
        let replaced = false;
        if (strings + 1 > this.offsets.length) {
            const offsets: Int32Array = this.allocator!.allocateInt32(Math.max(strings + 1, 2 * this.offsets.length));
            offsets.set(this.offsets);
            this.offsets = offsets;
            replaced = true;
        }
        if (bytes > this.bytes.length) {
            const larger: Uint8Array = this.allocator!.allocateUint8(Math.max(bytes, 2 * this.bytes.length));
            larger.set(this.bytes);
            this.bytes = larger;
            replaced = true;
        }
        if (replaced) {
            this.layoutVersion = this.header[SharedStringTableHeader.LAYOUT_VERSION]! + 1;
            this.header[SharedStringTableHeader.LAYOUT_VERSION] = this.layoutVersion;
        }
    }
}
