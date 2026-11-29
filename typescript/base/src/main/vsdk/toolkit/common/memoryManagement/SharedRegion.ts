import { SharedMemorySupport } from "../../../../java/concurrent/SharedMemorySupport.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { UnsupportedOperationException } from "../../../../java/lang/UnsupportedOperationException.js";

/**
What a `SharedRegion` gives a worker so it can read the same memory: the
shared buffers (shared, not copied, by the structured clone of a message) and
the number of bytes used in each one.
*/
export interface SharedRegionDescriptor {
    readonly buffers: readonly SharedArrayBuffer[];
    readonly usedBytes: readonly number[];
}

/**
Where a `SharedRegion.allocate` placed a range: its buffer and the offset of
its first byte, from which the caller builds the typed array view.
*/
export interface SharedRegionRange {
    readonly buffer: SharedArrayBuffer;
    readonly byteOffset: number;
}

/**
Memory shared between the threads (workers) of a computation, from which
`SharedArrayAllocator` carves the bulk arrays of a scene: a list of
`SharedArrayBuffer` chunks filled from the start (bump allocation), each
range aligned to `ALIGNMENT` bytes so a view of any element type fits it.

It has no Java counterpart (Java threads share one heap; see
`SharedMemorySupport`). A region belongs to the version of the data it holds
(a scene snapshot, a solve): ranges are never freed one by one; `clear`
releases the whole region, and the memory returns to the platform when no
view of it is left in any thread.

Writing: the owner of a region is the only thread that allocates in it, and
it fills the arrays before handing the region to the workers (main step 1 of
the flow of the plan: build, then attach). A worker gets the region with
`attach(describe())`: it reads the same bytes and can not allocate.

Growable buffers (`maxByteLength`), when the platform has them, let a chunk
take address space for `chunkBytes` but commit memory only as it is used;
otherwise each chunk is a fixed buffer of `chunkBytes` (or of the range that
needs it, if larger). The memory of a new buffer, or of a buffer that grows,
is zero, and a range is never handed out twice, so allocated arrays are
zero-filled as `ArrayAllocator` requires.
*/
export class SharedRegion {
    /** Alignment of every range: the size of the largest element (Float64) */
    public static readonly ALIGNMENT = 8;
    /** Size of the chunks of a region when none is given: 64 MiB */
    public static readonly DEFAULT_CHUNK_BYTES = 64 * 1024 * 1024;

    private readonly chunkBytes: number;
    private readonly attached: boolean;
    private buffers: SharedArrayBuffer[];
    private usedBytes: number[];

    /**
    @param chunkBytes size of each chunk (a range larger than it gets a
    chunk of its own size)
    @param attachedTo used by `attach` only: the buffers of the owner's
    region, read without allocating
    @throws UnsupportedOperationException when the platform has no shared
    memory (`SharedMemorySupport.isAvailable()` is false); callers check it
    first and keep the heap (`HeapArrayAllocator`) otherwise
    */
    public constructor(
        chunkBytes: number = SharedRegion.DEFAULT_CHUNK_BYTES,
        attachedTo: SharedRegionDescriptor | null = null,
    ) {
        if (attachedTo !== null) {
            if (attachedTo.buffers.length !== attachedTo.usedBytes.length) {
                throw new IllegalArgumentException("SharedRegion.attach: one used size per buffer expected");
            }
            this.chunkBytes = 0;
            this.attached = true;
            this.buffers = attachedTo.buffers.slice();
            this.usedBytes = attachedTo.usedBytes.slice();
            return;
        }
        if (!SharedMemorySupport.isAvailable()) {
            throw new UnsupportedOperationException(
                "SharedRegion: SharedArrayBuffer is not available (a browser page must be cross-origin isolated)",
            );
        }
        if (!(chunkBytes > 0)) {
            throw new IllegalArgumentException("SharedRegion: chunkBytes must be positive, not " + String(chunkBytes));
        }
        this.chunkBytes = SharedRegion.alignUp(chunkBytes);
        this.attached = false;
        this.buffers = [];
        this.usedBytes = [];
    }

    /**
    The region a worker reads: the buffers of the owner's region, as
    `describe` gave them. It can not allocate.
    @param descriptor what the owner's `describe()` gave
    */
    public static attach(descriptor: SharedRegionDescriptor): SharedRegion {
        return new SharedRegion(0, descriptor);
    }

    private static alignUp(value: number): number {
        return Math.ceil(value / SharedRegion.ALIGNMENT) * SharedRegion.ALIGNMENT;
    }

    /**
    A new range of the region, aligned to `ALIGNMENT`, filled with zeros.
    @param byteLength size of the range
    @return the buffer and offset of the range
    @throws IllegalStateException on an attached region (only the owner
    allocates)
    */
    public allocate(byteLength: number): SharedRegionRange {
        if (this.attached) {
            throw new IllegalStateException("SharedRegion: an attached region can not allocate");
        }
        if (!(byteLength >= 0) || !Number.isInteger(byteLength)) {
            throw new IllegalArgumentException("SharedRegion: invalid range size " + String(byteLength));
        }
        const size = SharedRegion.alignUp(byteLength);
        const last = this.buffers.length - 1;
        if (last >= 0) {
            const buffer = this.buffers[last]!;
            const offset = this.usedBytes[last]!;
            if (offset + size <= SharedMemorySupport.maximumByteLength(buffer)) {
                SharedRegion.commit(buffer, offset + size);
                this.usedBytes[last] = offset + size;
                return { buffer: buffer, byteOffset: offset };
            }
        }
        const reserved = Math.max(this.chunkBytes, size);
        // Growable: address space for the chunk, memory as it is used
        const buffer = SharedMemorySupport.isGrowableAvailable()
            ? SharedMemorySupport.newBuffer(Math.min(reserved, Math.max(size, SharedRegion.ALIGNMENT)), reserved)
            : SharedMemorySupport.newBuffer(reserved);
        SharedRegion.commit(buffer, size);
        this.buffers.push(buffer);
        this.usedBytes.push(size);
        return { buffer: buffer, byteOffset: 0 };
    }

    /** Makes a growable buffer hold at least `byteLength` bytes */
    private static commit(buffer: SharedArrayBuffer, byteLength: number): void {
        if (buffer.byteLength >= byteLength) {
            return;
        }
        const growable = buffer as unknown as { grow: (bytes: number) => void };
        const maximum = SharedMemorySupport.maximumByteLength(buffer);
        growable.grow(Math.min(maximum, Math.max(byteLength, 2 * buffer.byteLength)));
    }

    /** @return what a worker needs to `attach` to this region */
    public describe(): SharedRegionDescriptor {
        return { buffers: this.buffers.slice(), usedBytes: this.usedBytes.slice() };
    }

    /** @return true when this region was attached (a worker's view) */
    public isAttached(): boolean {
        return this.attached;
    }

    /** @return true when the view lies in one of the buffers of the region */
    public contains(view: ArrayBufferView): boolean {
        return this.buffers.indexOf(view.buffer as SharedArrayBuffer) >= 0;
    }

    public getNumberOfBuffers(): number {
        return this.buffers.length;
    }

    /** @return the bytes handed out, alignment included */
    public getUsedBytes(): number {
        let total = 0;
        for (let i = 0; i < this.usedBytes.length; i++) {
            total += this.usedBytes[i]!;
        }
        return total;
    }

    /** @return the bytes the buffers hold now (committed memory) */
    public getCommittedBytes(): number {
        let total = 0;
        for (let i = 0; i < this.buffers.length; i++) {
            total += this.buffers[i]!.byteLength;
        }
        return total;
    }

    /**
    Releases the whole region: its buffers are dropped here (the memory is
    freed when no thread keeps a view of them), and the next `allocate`
    starts a new chunk. Views given before keep their bytes.
    */
    public clear(): void {
        if (this.attached) {
            throw new IllegalStateException("SharedRegion: an attached region can not be cleared");
        }
        this.buffers = [];
        this.usedBytes = [];
    }
}
