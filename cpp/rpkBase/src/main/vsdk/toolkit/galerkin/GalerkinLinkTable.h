#ifndef __GALERKIN_LINK_TABLE__
#define __GALERKIN_LINK_TABLE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"

class Interaction;
class GalerkinElementTable;

/**
The links (interactions) of a Galerkin solve as a flat table: one row per
link, the columns being the receiver and source element numbers (see
GalerkinElementTable), the coupling coefficients (a fixed number per row,
the square of the basis size of the solve), the error estimate `deltaK`, the
visibility and the basis and cubature counts. This is the link layout of
`doc/gpuPlanResidentSolver.md`, as the CPU data structure (step 11 of
`doc/typeScriptSharedMemoryAllocationPlan.md`); the columns are allocated
through an ArrayAllocator, so that the TypeScript port can place them in
shared memory.

An Interaction is the handle of one row: the table keeps one handle per row,
so an `Interaction *` stays valid as long as its row is allocated, and the
code that keeps links in lists or passes them to functions is unchanged.

Rows live in chunks that never move, so the handles, the columns of existing
rows and the coefficient pointers stay valid while other rows are allocated.
`allocate` and `release` take a lock: the workers of a parallel Jacobi
iteration allocate the links they create. A row given by `allocate` is
cleared; the row released last is given first.
*/
class GalerkinLinkTable {
  public:
    static constexpr int CHUNK_BITS = 14;
    static constexpr int CHUNK_SIZE = 1 << CHUNK_BITS;
    static constexpr int CHUNK_MASK = CHUNK_SIZE - 1;
    static constexpr int MAXIMUM_CHUNKS = 1 << 17;

    explicit GalerkinLinkTable(
        int inCoefficientsPerLink,
        const GalerkinElementTable *inElements,
        ArrayAllocator *inAllocator);
    ~GalerkinLinkTable();
    GalerkinLinkTable(const GalerkinLinkTable &) = delete;
    GalerkinLinkTable &operator=(const GalerkinLinkTable &) = delete;

    /** @return the handle of a new cleared row */
    Interaction *allocate();

    /** Gives back the row of the handle */
    void release(Interaction *link);

    /** @return the handle of an allocated row */
    Interaction *getLink(int row) const;

    /** @return the number of coefficients of every row */
    int getCoefficientsPerLink() const {
        return coefficientsPerLink;
    }

    const GalerkinElementTable *getElements() const {
        return elements;
    }

    int getReceiver(int row) const { return chunk(row)->receiverCells[row & CHUNK_MASK]; }
    void setReceiver(int row, int element) { chunk(row)->receiverCells[row & CHUNK_MASK] = element; }
    int getSource(int row) const { return chunk(row)->sourceCells[row & CHUNK_MASK]; }
    void setSource(int row, int element) { chunk(row)->sourceCells[row & CHUNK_MASK] = element; }
    double *getCoefficients(int row) const {
        return chunk(row)->coefficientCells + static_cast<long int>(row & CHUNK_MASK) * coefficientsPerLink;
    }
    double getDeltaK(int row) const { return chunk(row)->deltaKCells[row & CHUNK_MASK]; }
    void setDeltaK(int row, double value) { chunk(row)->deltaKCells[row & CHUNK_MASK] = value; }
    unsigned char getVisibility(int row) const { return static_cast<unsigned char>(chunk(row)->visibilityCells[row & CHUNK_MASK]); }
    void setVisibility(int row, unsigned char value) { chunk(row)->visibilityCells[row & CHUNK_MASK] = static_cast<char>(value); }
    unsigned char getReceiverBasisSize(int row) const { return static_cast<unsigned char>(chunk(row)->receiverBasisSizeCells[row & CHUNK_MASK]); }
    void setReceiverBasisSize(int row, unsigned char value) { chunk(row)->receiverBasisSizeCells[row & CHUNK_MASK] = static_cast<char>(value); }
    unsigned char getSourceBasisSize(int row) const { return static_cast<unsigned char>(chunk(row)->sourceBasisSizeCells[row & CHUNK_MASK]); }
    void setSourceBasisSize(int row, unsigned char value) { chunk(row)->sourceBasisSizeCells[row & CHUNK_MASK] = static_cast<char>(value); }
    unsigned char getReceiverCubatureSize(int row) const { return static_cast<unsigned char>(chunk(row)->receiverCubatureSizeCells[row & CHUNK_MASK]); }
    void setReceiverCubatureSize(int row, unsigned char value) { chunk(row)->receiverCubatureSizeCells[row & CHUNK_MASK] = static_cast<char>(value); }

  private:
    class Chunk {
      public:
        java::ArrayList<int> receiver;
        java::ArrayList<int> source;
        java::ArrayList<double> coefficients;
        java::ArrayList<double> deltaK;
        java::ArrayList<char> visibility;
        java::ArrayList<char> receiverBasisSize;
        java::ArrayList<char> sourceBasisSize;
        java::ArrayList<char> receiverCubatureSize;
        // The cells of the columns (data() of the lists, which never grow)
        int *receiverCells;
        int *sourceCells;
        double *coefficientCells;
        double *deltaKCells;
        char *visibilityCells;
        char *receiverBasisSizeCells;
        char *sourceBasisSizeCells;
        char *receiverCubatureSizeCells;
        Interaction *links;
    };

    Chunk *chunk(int row) const {
        return chunks[row >> CHUNK_BITS];
    }

    void clearRow(int row);

    const int coefficientsPerLink;
    const GalerkinElementTable *elements;
    ArrayAllocator *allocator;
    Chunk **chunks;
    int rowCount;
    java::ArrayList<int> freeRows;
    java::ReentrantLock lock;
};

#endif
