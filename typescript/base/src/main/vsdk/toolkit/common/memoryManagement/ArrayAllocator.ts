/**
Allocator of the bulk arrays of the model: vertex and index arrays of the
meshes, the flat arrays of the acceleration structures and grids, image and
depth buffers, height fields and volumes. Every object holding such arrays
has an allocator (`HeapArrayAllocator` by default, `setArrayAllocator` to
change it) and allocates them through it in its init and build methods; the
structures a mesh builds take the allocator of the mesh.

The heap implementation allocates ordinary typed arrays. The point of the
interface is this port: `SharedArrayAllocator` places the arrays in shared
memory (`SharedArrayBuffer`s of a `SharedRegion`) so that workers read one
copy of the scene (main step 3 of the shared memory plan); the other ports
keep the same calls, so the ports stay 1:1.

The arrays come filled with zeros. The names follow the element types of
the typed arrays.
*/
export interface ArrayAllocator {
    allocateFloat64(length: number): Float64Array;
    allocateFloat32(length: number): Float32Array;
    allocateInt32(length: number): Int32Array;
    allocateUint8(length: number): Uint8Array;
    allocateUint32(length: number): Uint32Array;
    /** Bytes of the image pixels (Java: a direct `ByteBuffer`; cpp: the same
    array as `allocateUint8`) */
    allocateUint8Buffer(length: number): Uint8Array;
}
