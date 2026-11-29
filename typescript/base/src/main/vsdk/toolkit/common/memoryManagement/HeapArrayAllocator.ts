import type { ArrayAllocator } from "./ArrayAllocator.js";

/**
`ArrayAllocator` over the ordinary heap: each call returns a new typed
array of zeros. Stateless, so one instance serves every object.
*/
export class HeapArrayAllocator implements ArrayAllocator {
    private static readonly instance: HeapArrayAllocator = new HeapArrayAllocator();

    private constructor() {}

    /** @return the instance shared by every object (it has no state) */
    public static getInstance(): HeapArrayAllocator {
        return HeapArrayAllocator.instance;
    }

    public allocateFloat64(length: number): Float64Array {
        return new Float64Array(length);
    }

    public allocateFloat32(length: number): Float32Array {
        return new Float32Array(length);
    }

    public allocateInt32(length: number): Int32Array {
        return new Int32Array(length);
    }

    public allocateUint8(length: number): Uint8Array {
        return new Uint8Array(length);
    }

    public allocateUint32(length: number): Uint32Array {
        return new Uint32Array(length);
    }

    public allocateUint8Buffer(length: number): Uint8Array {
        return new Uint8Array(length);
    }
}
