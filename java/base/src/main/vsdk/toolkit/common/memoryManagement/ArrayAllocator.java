package vsdk.toolkit.common.memoryManagement;

import java.nio.ByteBuffer;

/**
Allocator of the bulk arrays of the model: vertex and index arrays of the
meshes, the flat arrays of the acceleration structures and grids, image and
depth buffers, height fields and volumes. Every object holding such arrays
has an allocator (`HeapArrayAllocator` by default, `setArrayAllocator` to
change it) and allocates them through it in its init and build methods; the
structures a mesh builds take the allocator of the mesh.

The heap implementation allocates ordinary arrays. The point of the
interface is the TypeScript port, where a shared implementation places the
arrays in shared memory so that workers read one copy of the scene (main
step 3 of the shared memory plan); the other ports keep the same calls, so
the ports stay 1:1.

The arrays come filled with zeros. The names follow the element types of
the typed arrays: `Uint32` gives an `int[]` in Java whose bits are read as
unsigned.
*/
public interface ArrayAllocator {
    double[] allocateFloat64(int length);
    float[] allocateFloat32(int length);
    int[] allocateInt32(int length);
    byte[] allocateUint8(int length);
    int[] allocateUint32(int length);
    /** Direct buffer of bytes, as the Java images keep their pixels (cpp:
    the same array as `allocateUint8`) */
    ByteBuffer allocateUint8Buffer(int length);
}
