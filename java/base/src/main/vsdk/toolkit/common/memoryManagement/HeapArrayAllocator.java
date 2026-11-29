package vsdk.toolkit.common.memoryManagement;

import java.nio.ByteBuffer;

/**
`ArrayAllocator` over the ordinary heap: each call allocates a new array,
filled with zeros. Stateless, so one instance serves every object and
thread.
*/
public final class HeapArrayAllocator implements ArrayAllocator {
    private static final HeapArrayAllocator INSTANCE = new HeapArrayAllocator();

    private HeapArrayAllocator()
    {
    }

    /** @return the instance shared by every object (it has no state) */
    public static HeapArrayAllocator getInstance()
    {
        return INSTANCE;
    }

    @Override
    public double[] allocateFloat64(int length)
    {
        return new double[length];
    }

    @Override
    public float[] allocateFloat32(int length)
    {
        return new float[length];
    }

    @Override
    public int[] allocateInt32(int length)
    {
        return new int[length];
    }

    @Override
    public byte[] allocateUint8(int length)
    {
        return new byte[length];
    }

    @Override
    public int[] allocateUint32(int length)
    {
        return new int[length];
    }

    @Override
    public ByteBuffer allocateUint8Buffer(int length)
    {
        return ByteBuffer.allocateDirect(length);
    }
}
