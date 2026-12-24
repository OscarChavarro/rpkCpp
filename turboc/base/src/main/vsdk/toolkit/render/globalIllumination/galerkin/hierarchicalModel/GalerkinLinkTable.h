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

Turbo C++ port note: this port has no parallel Jacobi iteration, and on DOS
VITRAL's `ReentrantLock` is single threaded (no-op mutexes); the lock is
kept to follow the cpp port. Under Turbo C++ 3.0 (large model, 16 bit
`int`, at most 64 KB per allocation) a chunk holds 64 rows, so that its
coefficient column stays below 64 KB for the cubic basis (64 rows of 100
coefficients, 51200 bytes), and the directory 511 chunks, so that every row
number fits in an `int`; the other builds take the cpp port's sizes. Rows
are given in the same order with any chunk size.
*/
class GalerkinLinkTable {
  private:
    class Chunk {
  public:
        ArrayList<int> receiver;
        ArrayList<int> source;
        ArrayList<double> coefficients;
        ArrayList<double> deltaK;
        ArrayList<char> visibility;
        ArrayList<char> receiverBasisSize;
        ArrayList<char> sourceBasisSize;
        ArrayList<char> receiverCubatureSize;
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

    Chunk *chunk(int row) const;

    void clearRow(int row);

    const int coefficientsPerLink;
    const GalerkinElementTable *elements;
    ArrayAllocator *allocator;
    Chunk **chunks;
    // Every worker reads the fields above at each access to a row, and writes
    // the ones below at each allocation: the padding keeps them in different
    // cache lines, wherever the heap places the table
    enum { CACHE_LINE_BYTES = 64 };
    char isolationBefore[CACHE_LINE_BYTES];
    int rowCount;
    ArrayList<int> freeRows;
    ReentrantLock lock;
    char isolationAfter[CACHE_LINE_BYTES];

    // Not copyable: declared, not defined
    GalerkinLinkTable(const GalerkinLinkTable &);
    GalerkinLinkTable &operator=(const GalerkinLinkTable &);

  public:
#ifdef __TURBOC__
    static const int CHUNK_BITS = 6;
#else
    static const int CHUNK_BITS = 14;
#endif
    static const int CHUNK_SIZE = 1 << CHUNK_BITS;
    static const int CHUNK_MASK = CHUNK_SIZE - 1;
#ifdef __TURBOC__
    static const int MAXIMUM_CHUNKS = 511;
#else
    static const int MAXIMUM_CHUNKS = 1 << 17;
#endif

    explicit GalerkinLinkTable(
        int inCoefficientsPerLink,
        const GalerkinElementTable *inElements,
        ArrayAllocator *inAllocator);
    ~GalerkinLinkTable();

    /** @return the handle of a new cleared row */
    Interaction *allocate();

    /** Gives back the row of the handle */
    void release(Interaction *link);

    /** @return the handle of an allocated row */
    Interaction *getLink(int row) const;

    /** @return the number of coefficients of every row */
    int getCoefficientsPerLink() const;

    const GalerkinElementTable *getElements() const;

    int getReceiver(int row) const;
    void setReceiver(int row, int element);
    int getSource(int row) const;
    void setSource(int row, int element);
    double *getCoefficients(int row) const;
    double getDeltaK(int row) const;
    void setDeltaK(int row, double value);
    unsigned char getVisibility(int row) const;
    void setVisibility(int row, unsigned char value);
    unsigned char getReceiverBasisSize(int row) const;
    void setReceiverBasisSize(int row, unsigned char value);
    unsigned char getSourceBasisSize(int row) const;
    void setSourceBasisSize(int row, unsigned char value);
    unsigned char getReceiverCubatureSize(int row) const;
    void setReceiverCubatureSize(int row, unsigned char value);
};

inline int
GalerkinLinkTable::getCoefficientsPerLink() const {
    return coefficientsPerLink;
}

inline const GalerkinElementTable *
GalerkinLinkTable::getElements() const {
    return elements;
}

inline int
GalerkinLinkTable::getReceiver(int row) const {
    return chunk(row)->receiverCells[row & CHUNK_MASK];
}

inline void
GalerkinLinkTable::setReceiver(int row, int element) {
    chunk(row)->receiverCells[row & CHUNK_MASK] = element;
}

inline int
GalerkinLinkTable::getSource(int row) const {
    return chunk(row)->sourceCells[row & CHUNK_MASK];
}

inline void
GalerkinLinkTable::setSource(int row, int element) {
    chunk(row)->sourceCells[row & CHUNK_MASK] = element;
}

inline double *
GalerkinLinkTable::getCoefficients(int row) const {
    return chunk(row)->coefficientCells + ((long int)(row & CHUNK_MASK)) * coefficientsPerLink;
}

inline double
GalerkinLinkTable::getDeltaK(int row) const {
    return chunk(row)->deltaKCells[row & CHUNK_MASK];
}

inline void
GalerkinLinkTable::setDeltaK(int row, double value) {
    chunk(row)->deltaKCells[row & CHUNK_MASK] = value;
}

inline unsigned char
GalerkinLinkTable::getVisibility(int row) const {
    return ((unsigned char)(chunk(row)->visibilityCells[row & CHUNK_MASK]));
}

inline void
GalerkinLinkTable::setVisibility(int row, unsigned char value) {
    chunk(row)->visibilityCells[row & CHUNK_MASK] = ((char)(value));
}

inline unsigned char
GalerkinLinkTable::getReceiverBasisSize(int row) const {
    return ((unsigned char)(chunk(row)->receiverBasisSizeCells[row & CHUNK_MASK]));
}

inline void
GalerkinLinkTable::setReceiverBasisSize(int row, unsigned char value) {
    chunk(row)->receiverBasisSizeCells[row & CHUNK_MASK] = ((char)(value));
}

inline unsigned char
GalerkinLinkTable::getSourceBasisSize(int row) const {
    return ((unsigned char)(chunk(row)->sourceBasisSizeCells[row & CHUNK_MASK]));
}

inline void
GalerkinLinkTable::setSourceBasisSize(int row, unsigned char value) {
    chunk(row)->sourceBasisSizeCells[row & CHUNK_MASK] = ((char)(value));
}

inline unsigned char
GalerkinLinkTable::getReceiverCubatureSize(int row) const {
    return ((unsigned char)(chunk(row)->receiverCubatureSizeCells[row & CHUNK_MASK]));
}

inline void
GalerkinLinkTable::setReceiverCubatureSize(int row, unsigned char value) {
    chunk(row)->receiverCubatureSizeCells[row & CHUNK_MASK] = ((char)(value));
}

inline GalerkinLinkTable::Chunk *
GalerkinLinkTable::chunk(int row) const {
    return chunks[row >> CHUNK_BITS];
}

#endif
