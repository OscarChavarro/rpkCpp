import type { ArrayAllocator } from "./ArrayAllocator.js";
import type { SharedRegion } from "./SharedRegion.js";

/**
`ArrayAllocator` over a `SharedRegion`: every array is a view of a range of
the region, so the workers that attach the region read the same arrays (one
copy of the scene) instead of a copy each. Main step 3 of the shared memory
plan; it has no Java or cpp counterpart, as those ports share one heap
between their threads (there the objects keep `HeapArrayAllocator`).

The arrays come filled with zeros (the region never hands out a range
twice). The allocator holds no state of its own: several objects may share
it, and the region it allocates in is `getRegion()`.
*/
export class SharedArrayAllocator implements ArrayAllocator {
    private readonly region: SharedRegion;

    /** @param inRegion region the arrays are allocated in (not attached) */
    public constructor(inRegion: SharedRegion) {
        this.region = inRegion;
    }

    public getRegion(): SharedRegion {
        return this.region;
    }

    public allocateFloat64(length: number): Float64Array {
        const range = this.region.allocate(length * Float64Array.BYTES_PER_ELEMENT);
        return new Float64Array(range.buffer, range.byteOffset, length);
    }

    public allocateFloat32(length: number): Float32Array {
        const range = this.region.allocate(length * Float32Array.BYTES_PER_ELEMENT);
        return new Float32Array(range.buffer, range.byteOffset, length);
    }

    public allocateInt32(length: number): Int32Array {
        const range = this.region.allocate(length * Int32Array.BYTES_PER_ELEMENT);
        return new Int32Array(range.buffer, range.byteOffset, length);
    }

    public allocateUint8(length: number): Uint8Array {
        const range = this.region.allocate(length);
        return new Uint8Array(range.buffer, range.byteOffset, length);
    }

    public allocateUint32(length: number): Uint32Array {
        const range = this.region.allocate(length * Uint32Array.BYTES_PER_ELEMENT);
        return new Uint32Array(range.buffer, range.byteOffset, length);
    }

    public allocateUint8Buffer(length: number): Uint8Array {
        return this.allocateUint8(length);
    }
}
