/**
What the platform offers for memory shared between threads (workers), and
helpers to allocate it.

It has no Java counterpart: Java threads share one heap. JavaScript workers
(Web Workers, `node:worker_threads`) share no objects; the only memory two of
them can both read and write is a `SharedArrayBuffer`, seen through typed
arrays and synchronized with `Atomics`. A `SharedArrayBuffer` posted to a
worker is shared, not copied, by the structured clone.

In a browser, `SharedArrayBuffer` exists only in a cross-origin isolated page
(served with `Cross-Origin-Opener-Policy: same-origin` and
`Cross-Origin-Embedder-Policy: require-corp` or `credentialless`). Callers
check `isAvailable` and keep a copying fallback when it is false.
*/
export class SharedMemorySupport {
    private constructor() {}

    /** @return true when `SharedArrayBuffer` and `Atomics` can be used */
    public static isAvailable(): boolean {
        if (typeof SharedArrayBuffer !== "function" || typeof Atomics !== "object") {
            return false;
        }
        const isolated: unknown = (globalThis as { crossOriginIsolated?: unknown }).crossOriginIsolated;
        // Node has no `crossOriginIsolated`; a browser page that is not isolated
        // reports false (and normally has no `SharedArrayBuffer` either)
        return isolated !== false;
    }

    /**
    @return true when `SharedArrayBuffer`s can grow (`maxByteLength`), which
    lets a reservation of address space be committed only as it is used
    */
    public static isGrowableAvailable(): boolean {
        if (!SharedMemorySupport.isAvailable()) {
            return false;
        }
        try {
            const buffer = SharedMemorySupport.newBuffer(8, 16);
            return SharedMemorySupport.maximumByteLength(buffer) === 16;
        } catch {
            return false;
        }
    }

    /**
    @param byteLength initial size in bytes
    @param maximumByteLength size the buffer may grow to; when growable buffers
    are not available the buffer is fixed at `byteLength`
    @return a new shared buffer, filled with zeros
    */
    public static newBuffer(byteLength: number, maximumByteLength: number = byteLength): SharedArrayBuffer {
        if (maximumByteLength > byteLength) {
            try {
                return new (
                    SharedArrayBuffer as unknown as new (
                        length: number,
                        options: { maxByteLength: number },
                    ) => SharedArrayBuffer
                )(byteLength, { maxByteLength: maximumByteLength });
            } catch {
                // Without growable buffers: a fixed one
            }
        }
        return new SharedArrayBuffer(byteLength);
    }

    /**
    @param numberOfWords number of 32 bit words
    @return a new shared `Int32Array` of zeros, as the words of the
    synchronization objects of this package (`SharedLock`, `SharedBarrier`...)
    */
    public static newWords(numberOfWords: number): Int32Array {
        return new Int32Array(SharedMemorySupport.newBuffer(4 * numberOfWords));
    }

    /**
    @return the size a buffer may grow to (its size when it can not grow)
    */
    public static maximumByteLength(buffer: ArrayBufferLike): number {
        const growable = buffer as unknown as { maxByteLength?: number; growable?: boolean };
        return growable.growable === true && growable.maxByteLength !== undefined
            ? growable.maxByteLength
            : buffer.byteLength;
    }

    /**
    Makes the growable buffer of a length-tracking view (one built without a
    length, i.e. `new Float64Array(buffer)`) hold at least the given number of
    elements, at least doubling its size when it grows. Only the thread that
    writes the view during a phase may grow it; the other threads see the new
    length through their own length-tracking views.
    @param view length-tracking view of a growable buffer
    @param length number of elements needed
    @return false when the buffer can not hold that many elements (its maximum
    size is reached); the view is then unchanged
    */
    public static ensureLength(
        view: ArrayBufferView & { readonly length: number; readonly BYTES_PER_ELEMENT: number },
        length: number,
    ): boolean {
        if (view.length >= length) {
            return true;
        }
        const buffer = view.buffer as unknown as { byteLength: number; grow?: (bytes: number) => void };
        const bytes: number = length * view.BYTES_PER_ELEMENT;
        const maximum: number = SharedMemorySupport.maximumByteLength(view.buffer);
        if (bytes > maximum || buffer.grow === undefined) {
            return false;
        }
        buffer.grow(Math.min(maximum, Math.max(bytes, 2 * buffer.byteLength)));
        return true;
    }
}
