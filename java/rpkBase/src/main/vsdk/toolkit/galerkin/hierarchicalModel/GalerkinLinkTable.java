package vsdk.toolkit.galerkin.hierarchicalModel;

import java.util.concurrent.locks.ReentrantLock;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;

/**
The links (interactions) of a Galerkin solve as a flat table: one row per
link, the columns being the receiver and source element numbers (rows of the
GalerkinElementTable), the coupling coefficients (a fixed number per row,
the square of the basis size of the solve), the error estimate `deltaK`, the
visibility and the basis and cubature counts. This is the link layout of
`doc/gpuPlanResidentSolver.md`, as the CPU data structure (step 11 of
`doc/typeScriptSharedMemoryAllocationPlan.md`); the columns are allocated
through an ArrayAllocator, so that the TypeScript port can place them in
shared memory.

An Interaction is the handle of one row: the table keeps one handle per row,
so an Interaction reference stays valid as long as its row is allocated, and
the code that keeps links in lists or passes them to functions is unchanged.

Rows live in chunks that never move, so the handles and the columns of
existing rows stay valid while other rows are allocated. `allocate` and
`release` take a lock: the workers of a parallel Jacobi iteration allocate
the links they create. A row given by `allocate` is cleared; the row released
last is given first.
*/
public final class GalerkinLinkTable {
    public static final int CHUNK_BITS = 14;
    public static final int CHUNK_SIZE = 1 << CHUNK_BITS;
    public static final int CHUNK_MASK = CHUNK_SIZE - 1;
    public static final int MAXIMUM_CHUNKS = 1 << 17;

    private static final class Chunk {
        private final int[] receiver;
        private final int[] source;
        private final double[] coefficients;
        private final double[] deltaK;
        private final byte[] visibility;
        private final byte[] receiverBasisSize;
        private final byte[] sourceBasisSize;
        private final byte[] receiverCubatureSize;
        private final Interaction[] links;

        private Chunk(ArrayAllocator allocator, int coefficientsPerLink) {
            receiver = allocator.allocateInt32(CHUNK_SIZE);
            source = allocator.allocateInt32(CHUNK_SIZE);
            coefficients = allocator.allocateFloat64(CHUNK_SIZE * coefficientsPerLink);
            deltaK = allocator.allocateFloat64(CHUNK_SIZE);
            visibility = allocator.allocateUint8(CHUNK_SIZE);
            receiverBasisSize = allocator.allocateUint8(CHUNK_SIZE);
            sourceBasisSize = allocator.allocateUint8(CHUNK_SIZE);
            receiverCubatureSize = allocator.allocateUint8(CHUNK_SIZE);
            links = new Interaction[CHUNK_SIZE];
        }
    }

    private final int coefficientsPerLink;
    private final GalerkinElementTable elements;
    private final ArrayAllocator allocator;
    private final Chunk[] chunks;
    private int rowCount;
    // Java: a stack of ints instead of the ArrayList<int> of C++ (no boxing)
    private int[] freeRows;
    private int freeRowCount;
    private final ReentrantLock lock;

    public GalerkinLinkTable(
        int inCoefficientsPerLink,
        GalerkinElementTable inElements,
        ArrayAllocator inAllocator)
    {
        coefficientsPerLink = inCoefficientsPerLink;
        elements = inElements;
        allocator = inAllocator;
        chunks = new Chunk[MAXIMUM_CHUNKS];
        rowCount = 0;
        freeRows = new int[1024];
        freeRowCount = 0;
        lock = new ReentrantLock();
    }

    /** @return the handle of a new cleared row */
    public Interaction allocate() {
        lock.lock();
        try {
            int row;
            if ( freeRowCount > 0 ) {
                freeRowCount--;
                row = freeRows[freeRowCount];
            } else {
                row = rowCount;
                final int chunkIndex = row >> CHUNK_BITS;
                if ( chunkIndex >= MAXIMUM_CHUNKS ) {
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "allocate", "Too many Galerkin links");
                }
                if ( chunks[chunkIndex] == null ) {
                    Chunk newChunk = new Chunk(allocator, coefficientsPerLink);
                    final int firstRow = chunkIndex << CHUNK_BITS;
                    for ( int i = 0; i < CHUNK_SIZE; i++ ) {
                        newChunk.links[i] = new Interaction();
                        newChunk.links[i].attach(this, firstRow + i);
                    }
                    chunks[chunkIndex] = newChunk;
                }
                rowCount++;
            }
            clearRow(row);
            return getLink(row);
        } finally {
            lock.unlock();
        }
    }

    /** Gives back the row of the handle */
    public void release(Interaction link) {
        lock.lock();
        try {
            if ( freeRowCount == freeRows.length ) {
                int[] grown = new int[freeRows.length * 2];
                System.arraycopy(freeRows, 0, grown, 0, freeRowCount);
                freeRows = grown;
            }
            freeRows[freeRowCount] = link.getRow();
            freeRowCount++;
        } finally {
            lock.unlock();
        }
    }

    /** @return the handle of an allocated row */
    public Interaction getLink(int row) {
        return chunk(row).links[row & CHUNK_MASK];
    }

    /** @return the number of coefficients of every row */
    public int getCoefficientsPerLink() {
        return coefficientsPerLink;
    }

    public GalerkinElementTable getElements() {
        return elements;
    }

    public int getReceiver(int row) {
        return chunk(row).receiver[row & CHUNK_MASK];
    }

    public void setReceiver(int row, int element) {
        chunk(row).receiver[row & CHUNK_MASK] = element;
    }

    public int getSource(int row) {
        return chunk(row).source[row & CHUNK_MASK];
    }

    public void setSource(int row, int element) {
        chunk(row).source[row & CHUNK_MASK] = element;
    }

    /**
    Java: the column array that holds the coefficients of the row, from
    getCoefficientsOffset (C++ returns a pointer to the first one)
    */
    public double[] getCoefficients(int row) {
        return chunk(row).coefficients;
    }

    public int getCoefficientsOffset(int row) {
        return (row & CHUNK_MASK) * coefficientsPerLink;
    }

    public double getCoefficient(int row, int index) {
        return chunk(row).coefficients[(row & CHUNK_MASK) * coefficientsPerLink + index];
    }

    public void setCoefficient(int row, int index, double value) {
        chunk(row).coefficients[(row & CHUNK_MASK) * coefficientsPerLink + index] = value;
    }

    public double getDeltaK(int row) {
        return chunk(row).deltaK[row & CHUNK_MASK];
    }

    public void setDeltaK(int row, double value) {
        chunk(row).deltaK[row & CHUNK_MASK] = value;
    }

    public byte getVisibility(int row) {
        return chunk(row).visibility[row & CHUNK_MASK];
    }

    public void setVisibility(int row, byte value) {
        chunk(row).visibility[row & CHUNK_MASK] = value;
    }

    public byte getReceiverBasisSize(int row) {
        return chunk(row).receiverBasisSize[row & CHUNK_MASK];
    }

    public void setReceiverBasisSize(int row, byte value) {
        chunk(row).receiverBasisSize[row & CHUNK_MASK] = value;
    }

    public byte getSourceBasisSize(int row) {
        return chunk(row).sourceBasisSize[row & CHUNK_MASK];
    }

    public void setSourceBasisSize(int row, byte value) {
        chunk(row).sourceBasisSize[row & CHUNK_MASK] = value;
    }

    public byte getReceiverCubatureSize(int row) {
        return chunk(row).receiverCubatureSize[row & CHUNK_MASK];
    }

    public void setReceiverCubatureSize(int row, byte value) {
        chunk(row).receiverCubatureSize[row & CHUNK_MASK] = value;
    }

    private Chunk chunk(int row) {
        return chunks[row >> CHUNK_BITS];
    }

    private void clearRow(int row) {
        Chunk rowChunk = chunk(row);
        final int index = row & CHUNK_MASK;
        rowChunk.receiver[index] = -1;
        rowChunk.source[index] = -1;
        final int first = index * coefficientsPerLink;
        for ( int i = 0; i < coefficientsPerLink; i++ ) {
            rowChunk.coefficients[first + i] = 0.0;
        }
        rowChunk.deltaK[index] = 0.0;
        rowChunk.visibility[index] = 0;
        rowChunk.receiverBasisSize[index] = 0;
        rowChunk.sourceBasisSize[index] = 0;
        rowChunk.receiverCubatureSize[index] = 0;
    }
}
