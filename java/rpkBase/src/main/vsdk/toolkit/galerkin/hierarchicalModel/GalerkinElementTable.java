package vsdk.toolkit.galerkin.hierarchicalModel;

import java.util.concurrent.locks.ReentrantLock;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;

/**
The elements of a Galerkin solve as a flat table: one row per element number,
the columns being the Galerkin data of the element (the element layout of
`doc/gpuPlanResidentSolver.md` as far as the current solver needs it, step 11
of `doc/typeScriptSharedMemoryAllocationPlan.md`):

- radiance, received radiance and un-shot radiance: a fixed number of
  coefficients per row (the basis size of the largest basis of the basis type
  of the solve), three doubles per coefficient; the un-shot column of a chunk
  is allocated only when a row of it asks for un-shot radiance (South-well)
- Ed (diffuse emittance) and Rd (reflectance), three doubles each
- area, minimum area, blocker size and the four potentials (total,
  received, un-shot, direct)
- flags (ElementFlags), basis size, basis used, child number (position in the
  regular parent, or NOT_A_REGULAR_SUB_ELEMENT), whether the row has un-shot
  radiance
- the number of patches of a cluster, the parent number and the number of the
  first regular child (-1 when there is none; the four regular children of an
  element have consecutive numbers, see reserve)

The columns are allocated through an ArrayAllocator, so that the TypeScript
port can place them in shared memory. The colour columns are double columns:
C++ places ColorRgb objects over them, Java GalerkinElement keeps ColorRgbCell
views over (cells, offset) (getRadianceCells, getCoefficientOffset & co.).

A GalerkinElement is the handle of one row: the table keeps, per number, its
handle (getElement), which replaces the element registry of step 11.1c.

Rows live in chunks that never move, so numbers, handles and the colour
columns given by getRadianceCells & co. stay valid while other rows are
allocated.
`reserve`, `attach`, `release` and the allocation of un-shot coefficients
take a lock (the workers of a parallel Jacobi iteration subdivide elements);
reading a row does not. Numbers are not reused: a released row stays
allocated, with no handle, until the table is dropped.
*/
public final class GalerkinElementTable {
    public static final int CHUNK_BITS = 14;
    public static final int CHUNK_SIZE = 1 << CHUNK_BITS;
    public static final int CHUNK_MASK = CHUNK_SIZE - 1;
    public static final int MAXIMUM_CHUNKS = 1 << 16;

    private static final class Chunk {
        private final double[] radiance;
        private final double[] receivedRadiance;
        private double[] unShotRadiance; // null until a row asks for it
        private final double[] ed; // Three doubles per row
        private final double[] rd; // Three doubles per row
        private final double[] area;
        private final double[] minimumArea;
        private final double[] blockerSize;
        private final double[] potential;
        private final double[] receivedPotential;
        private final double[] unShotPotential;
        private final double[] directPotential;
        private final byte[] flags;
        private final byte[] basisSize;
        private final byte[] basisUsed;
        private final byte[] childNumber;
        private final byte[] hasUnShotRadiance;
        private final int[] numberOfPatches;
        private final int[] parent;
        private final int[] firstRegularChild;
        private final GalerkinElement[] handles;

        private Chunk(ArrayAllocator allocator, int coefficientsPerElement) {
            radiance = allocator.allocateFloat64(CHUNK_SIZE * coefficientsPerElement * 3);
            receivedRadiance = allocator.allocateFloat64(CHUNK_SIZE * coefficientsPerElement * 3);
            unShotRadiance = null;
            ed = allocator.allocateFloat64(CHUNK_SIZE * 3);
            rd = allocator.allocateFloat64(CHUNK_SIZE * 3);
            area = allocator.allocateFloat64(CHUNK_SIZE);
            minimumArea = allocator.allocateFloat64(CHUNK_SIZE);
            blockerSize = allocator.allocateFloat64(CHUNK_SIZE);
            potential = allocator.allocateFloat64(CHUNK_SIZE);
            receivedPotential = allocator.allocateFloat64(CHUNK_SIZE);
            unShotPotential = allocator.allocateFloat64(CHUNK_SIZE);
            directPotential = allocator.allocateFloat64(CHUNK_SIZE);
            flags = allocator.allocateUint8(CHUNK_SIZE);
            basisSize = allocator.allocateUint8(CHUNK_SIZE);
            basisUsed = allocator.allocateUint8(CHUNK_SIZE);
            childNumber = allocator.allocateUint8(CHUNK_SIZE);
            hasUnShotRadiance = allocator.allocateUint8(CHUNK_SIZE);
            numberOfPatches = allocator.allocateInt32(CHUNK_SIZE);
            parent = allocator.allocateInt32(CHUNK_SIZE);
            firstRegularChild = allocator.allocateInt32(CHUNK_SIZE);
            handles = new GalerkinElement[CHUNK_SIZE];
        }
    }

    private final int coefficientsPerElement;
    private final ArrayAllocator allocator;
    private final Chunk[] chunks;
    private int rowCount;
    private int liveCount;
    private final ReentrantLock lock;

    public GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator inAllocator) {
        coefficientsPerElement = inCoefficientsPerElement;
        allocator = inAllocator;
        chunks = new Chunk[MAXIMUM_CHUNKS];
        rowCount = 0;
        liveCount = 0;
        lock = new ReentrantLock();
    }

    /**
    Allocates count consecutive cleared rows, without handles, and returns
    the first number
    */
    public int reserve(int count) {
        lock.lock();
        try {
            final int first = rowCount;
            for ( int i = 0; i < count; i++ ) {
                final int number = rowCount;
                final int chunkIndex = number >> CHUNK_BITS;
                if ( chunkIndex >= MAXIMUM_CHUNKS ) {
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "reserve", "Too many Galerkin elements");
                }
                if ( chunks[chunkIndex] == null ) {
                    chunks[chunkIndex] = new Chunk(allocator, coefficientsPerElement);
                }
                rowCount++;
                clearRow(number);
            }
            return first;
        } finally {
            lock.unlock();
        }
    }

    /** Binds the handle of a reserved row */
    public void attach(int number, GalerkinElement element) {
        lock.lock();
        try {
            chunk(number).handles[number & CHUNK_MASK] = element;
            liveCount++;
        } finally {
            lock.unlock();
        }
    }

    /** Forgets the handle of the row (its number is not reused) */
    public void release(int number) {
        lock.lock();
        try {
            if ( number >= 0 && number < rowCount && chunk(number).handles[number & CHUNK_MASK] != null ) {
                chunk(number).handles[number & CHUNK_MASK] = null;
                liveCount--;
            }
        } finally {
            lock.unlock();
        }
    }

    /** @return the handle of the number, or null after release */
    public GalerkinElement getElement(int number) {
        return chunk(number).handles[number & CHUNK_MASK];
    }

    /** @return how many numbers were given */
    public int size() {
        return rowCount;
    }

    /** @return how many rows have a handle */
    public int getNumberOfLiveElements() {
        return liveCount;
    }

    /** @return the number of radiance coefficients of every row */
    public int getCoefficientsPerElement() {
        return coefficientsPerElement;
    }

    /** The radiance column of the row's chunk (see getCoefficientOffset) */
    public double[] getRadianceCells(int number) {
        return chunk(number).radiance;
    }

    /** The received radiance column of the row's chunk (see getCoefficientOffset) */
    public double[] getReceivedRadianceCells(int number) {
        return chunk(number).receivedRadiance;
    }

    /**
    The un-shot radiance column of the row's chunk (see getCoefficientOffset),
    or null when the row has no un-shot radiance
    */
    public double[] getUnShotRadianceCells(int number) {
        final Chunk rowChunk = chunk(number);
        if ( rowChunk.hasUnShotRadiance[number & CHUNK_MASK] == 0 ) {
            return null;
        }
        return rowChunk.unShotRadiance;
    }

    /** Index of the first double of the row's coefficients in the radiance columns */
    public int getCoefficientOffset(int number) {
        return (number & CHUNK_MASK) * coefficientsPerElement * 3;
    }

    /** Whether the row has un-shot radiance */
    public boolean hasUnShotRadiance(int number) {
        return chunk(number).hasUnShotRadiance[number & CHUNK_MASK] != 0;
    }

    /**
    Gives (with cleared coefficients) or takes the un-shot radiance of the row;
    the coefficients are kept while the row keeps it
    */
    public void setHasUnShotRadiance(int number, boolean value) {
        final Chunk rowChunk = chunk(number);
        final int index = number & CHUNK_MASK;
        if ( !value ) {
            rowChunk.hasUnShotRadiance[index] = 0;
            return;
        }
        lock.lock();
        try {
            if ( rowChunk.unShotRadiance == null ) {
                rowChunk.unShotRadiance = allocator.allocateFloat64(CHUNK_SIZE * coefficientsPerElement * 3);
            }
        } finally {
            lock.unlock();
        }
        if ( rowChunk.hasUnShotRadiance[index] == 0 ) {
            final int first = index * coefficientsPerElement * 3;
            for ( int i = 0; i < coefficientsPerElement * 3; i++ ) {
                rowChunk.unShotRadiance[first + i] = 0.0;
            }
            rowChunk.hasUnShotRadiance[index] = 1;
        }
    }

    /** The Ed column of the row's chunk (see getColorOffset) */
    public double[] getEdCells(int number) {
        return chunk(number).ed;
    }

    /** The Rd column of the row's chunk (see getColorOffset) */
    public double[] getRdCells(int number) {
        return chunk(number).rd;
    }

    /** Index of the first double of the row's colour in the Ed and Rd columns */
    public int getColorOffset(int number) {
        return (number & CHUNK_MASK) * 3;
    }

    public void setEd(int number, double r, double g, double b) {
        final double[] cells = chunk(number).ed;
        final int i = (number & CHUNK_MASK) * 3;
        cells[i] = r;
        cells[i + 1] = g;
        cells[i + 2] = b;
    }

    public void setRd(int number, double r, double g, double b) {
        final double[] cells = chunk(number).rd;
        final int i = (number & CHUNK_MASK) * 3;
        cells[i] = r;
        cells[i + 1] = g;
        cells[i + 2] = b;
    }

    public double getArea(int number) {
        return chunk(number).area[number & CHUNK_MASK];
    }

    public void setArea(int number, double value) {
        chunk(number).area[number & CHUNK_MASK] = value;
    }

    public double getMinimumArea(int number) {
        return chunk(number).minimumArea[number & CHUNK_MASK];
    }

    public void setMinimumArea(int number, double value) {
        chunk(number).minimumArea[number & CHUNK_MASK] = value;
    }

    public double getBlockerSize(int number) {
        return chunk(number).blockerSize[number & CHUNK_MASK];
    }

    public void setBlockerSize(int number, double value) {
        chunk(number).blockerSize[number & CHUNK_MASK] = value;
    }

    public double getPotential(int number) {
        return chunk(number).potential[number & CHUNK_MASK];
    }

    public void setPotential(int number, double value) {
        chunk(number).potential[number & CHUNK_MASK] = value;
    }

    public double getReceivedPotential(int number) {
        return chunk(number).receivedPotential[number & CHUNK_MASK];
    }

    public void setReceivedPotential(int number, double value) {
        chunk(number).receivedPotential[number & CHUNK_MASK] = value;
    }

    public double getUnShotPotential(int number) {
        return chunk(number).unShotPotential[number & CHUNK_MASK];
    }

    public void setUnShotPotential(int number, double value) {
        chunk(number).unShotPotential[number & CHUNK_MASK] = value;
    }

    public double getDirectPotential(int number) {
        return chunk(number).directPotential[number & CHUNK_MASK];
    }

    public void setDirectPotential(int number, double value) {
        chunk(number).directPotential[number & CHUNK_MASK] = value;
    }

    /** The flags (ElementFlags masks, 0..255) */
    public int getFlags(int number) {
        return chunk(number).flags[number & CHUNK_MASK] & 0xFF;
    }

    public void setFlags(int number, int value) {
        chunk(number).flags[number & CHUNK_MASK] = (byte)value;
    }

    public byte getBasisSize(int number) {
        return chunk(number).basisSize[number & CHUNK_MASK];
    }

    public void setBasisSize(int number, byte value) {
        chunk(number).basisSize[number & CHUNK_MASK] = value;
    }

    public byte getBasisUsed(int number) {
        return chunk(number).basisUsed[number & CHUNK_MASK];
    }

    public void setBasisUsed(int number, byte value) {
        chunk(number).basisUsed[number & CHUNK_MASK] = value;
    }

    public int getChildNumber(int number) {
        return chunk(number).childNumber[number & CHUNK_MASK];
    }

    public void setChildNumber(int number, int value) {
        chunk(number).childNumber[number & CHUNK_MASK] = (byte)value;
    }

    public int getNumberOfPatches(int number) {
        return chunk(number).numberOfPatches[number & CHUNK_MASK];
    }

    public void setNumberOfPatches(int number, int value) {
        chunk(number).numberOfPatches[number & CHUNK_MASK] = value;
    }

    public int getParent(int number) {
        return chunk(number).parent[number & CHUNK_MASK];
    }

    public void setParent(int number, int value) {
        chunk(number).parent[number & CHUNK_MASK] = value;
    }

    public int getFirstRegularChild(int number) {
        return chunk(number).firstRegularChild[number & CHUNK_MASK];
    }

    public void setFirstRegularChild(int number, int value) {
        chunk(number).firstRegularChild[number & CHUNK_MASK] = value;
    }

    private Chunk chunk(int number) {
        return chunks[number >> CHUNK_BITS];
    }

    private void clearRow(int number) {
        final Chunk rowChunk = chunk(number);
        final int index = number & CHUNK_MASK;
        final int first = index * coefficientsPerElement * 3;
        for ( int i = 0; i < coefficientsPerElement * 3; i++ ) {
            rowChunk.radiance[first + i] = 0.0;
            rowChunk.receivedRadiance[first + i] = 0.0;
        }
        for ( int i = 0; i < 3; i++ ) {
            rowChunk.ed[index * 3 + i] = 0.0;
            rowChunk.rd[index * 3 + i] = 0.0;
        }
        rowChunk.area[index] = 0.0;
        rowChunk.minimumArea[index] = 0.0;
        rowChunk.blockerSize[index] = 0.0;
        rowChunk.potential[index] = 0.0;
        rowChunk.receivedPotential[index] = 0.0;
        rowChunk.unShotPotential[index] = 0.0;
        rowChunk.directPotential[index] = 0.0;
        rowChunk.flags[index] = 0;
        rowChunk.basisSize[index] = 0;
        rowChunk.basisUsed[index] = 0;
        rowChunk.childNumber[index] = 0;
        rowChunk.hasUnShotRadiance[index] = 0;
        rowChunk.numberOfPatches[index] = 0;
        rowChunk.parent[index] = -1;
        rowChunk.firstRegularChild[index] = -1;
        rowChunk.handles[index] = null;
    }
}
