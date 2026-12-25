#ifndef __GALERKIN_ELEMENT_TABLE__
#define __GALERKIN_ELEMENT_TABLE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"

class GalerkinElement;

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
port can place them in shared memory. A GalerkinElement is the handle of one
row: the table keeps, per number, a pointer to its handle (getElement), which
replaces the element registry of step 11.1c.

Rows live in chunks that never move, so numbers, handle pointers and the
coefficient pointers given by getRadiance & co. stay valid while other rows
are allocated. `reserve`, `attach`, `release` and the allocation of the
un-shot column take a lock (the workers of a parallel Jacobi iteration
subdivide elements); reading a row does not. Numbers are not reused: a
released row stays allocated, with no handle, until the table is destroyed.

Turbo C++ port note: this port has no threads (no parallel Jacobi); on DOS
VITRAL's `ReentrantLock` is single threaded (no-op mutexes), and the lock is
kept to follow the cpp port. Under Turbo C++ 3.0
(large model, 16 bit `int`, at most 64 KB per allocation) a chunk holds 256
rows, so that its radiance columns stay below 64 KB for the cubic basis
(256 rows of 10 colors of 24 bytes, 61440 bytes), and the directory 127
chunks, so that every number fits in an `int`; the other builds take the cpp
port's sizes. Numbers are given in the same order with any chunk size.
*/
class GalerkinElementTable {
  private:
    class Chunk {
  public:
        ArrayList<double> radiance;
        ArrayList<double> receivedRadiance;
        ArrayList<double> unShotRadiance; // Empty until a row asks for it
        ArrayList<double> selfEmittedRadiance;
        ArrayList<double> diffuseReflectance;
        ArrayList<double> area;
        ArrayList<double> minimumArea;
        ArrayList<double> blockerSize;
        ArrayList<double> potential;
        ArrayList<double> receivedPotential;
        ArrayList<double> unShotPotential;
        ArrayList<double> directPotential;
        ArrayList<char> flags;
        ArrayList<char> basisSize;
        ArrayList<char> basisUsed;
        ArrayList<char> childNumber;
        ArrayList<char> hasUnShotRadiance;
        ArrayList<int> numberOfPatches;
        ArrayList<int> parent;
        ArrayList<int> firstRegularChild;
        // The cells of the columns (data() of the lists, which never grow);
        // the color columns hold ColorRgb objects built over their doubles
        /// BORROW: cells of the column list `radiance` of this chunk, which owns them; never
        /// deleted here.
        ColorRgb *radianceCellsRef;
        /// BORROW: cells of the column list `receivedRadiance` of this chunk, which owns them;
        /// never deleted here.
        ColorRgb *receivedRadianceCellsRef;
        /// BORROW: cells of the column list `unShotRadiance` of this chunk, which owns them; never
        /// deleted here; null until a row asks for it.
        ColorRgb *unShotRadianceCellsRef;
        /// BORROW: cells of the column list `selfEmittedRadiance` of this chunk, which owns them;
        /// never deleted here.
        ColorRgb *selfEmittedRadianceCellsRef;
        /// BORROW: cells of the column list `diffuseReflectance` of this chunk, which owns them;
        /// never deleted here.
        ColorRgb *diffuseReflectanceCellsRef;
        /// BORROW: cells of the column list `area` of this chunk, which owns them; never deleted
        /// here.
        double *areaCellsRef;
        /// BORROW: cells of the column list `minimumArea` of this chunk, which owns them; never
        /// deleted here.
        double *minimumAreaCellsRef;
        /// BORROW: cells of the column list `blockerSize` of this chunk, which owns them; never
        /// deleted here.
        double *blockerSizeCellsRef;
        /// BORROW: cells of the column list `potential` of this chunk, which owns them; never
        /// deleted here.
        double *potentialCellsRef;
        /// BORROW: cells of the column list `receivedPotential` of this chunk, which owns them;
        /// never deleted here.
        double *receivedPotentialCellsRef;
        /// BORROW: cells of the column list `unShotPotential` of this chunk, which owns them; never
        /// deleted here.
        double *unShotPotentialCellsRef;
        /// BORROW: cells of the column list `directPotential` of this chunk, which owns them; never
        /// deleted here.
        double *directPotentialCellsRef;
        /// BORROW: cells of the column list `flags` of this chunk, which owns them; never deleted
        /// here.
        char *flagsCellsRef;
        /// BORROW: cells of the column list `basisSize` of this chunk, which owns them; never
        /// deleted here.
        char *basisSizeCellsRef;
        /// BORROW: cells of the column list `basisUsed` of this chunk, which owns them; never
        /// deleted here.
        char *basisUsedCellsRef;
        /// BORROW: cells of the column list `childNumber` of this chunk, which owns them; never
        /// deleted here.
        char *childNumberCellsRef;
        /// BORROW: cells of the column list `hasUnShotRadiance` of this chunk, which owns them;
        /// never deleted here.
        char *hasUnShotRadianceCellsRef;
        /// BORROW: cells of the column list `numberOfPatches` of this chunk, which owns them; never
        /// deleted here.
        int *numberOfPatchesCellsRef;
        /// BORROW: cells of the column list `parent` of this chunk, which owns them; never deleted
        /// here.
        int *parentCellsRef;
        /// BORROW: cells of the column list `firstRegularChild` of this chunk, which owns them;
        /// never deleted here.
        int *firstRegularChildCellsRef;
        /// OWN: array deleted in `GalerkinElementTable::~GalerkinElementTable`; the elements it
        /// points to belong to the solver.
        GalerkinElement **handleCells;
};

    /// BORROW (return): element of `chunks`; never deleted by the caller.
    Chunk *chunk(int number) const;

    /// BORROW (return): cells of the given column list, which owns them; never deleted by the
    /// caller.
    ColorRgb *allocateColors(ArrayList<double> &column, long int count);
    /// OWN (return): new object; the caller deletes it.
    Chunk *newChunk();
    void clearRow(int number);

    const int coefficientsPerElement;
    /// BORROW: shared allocator (`HeapArrayAllocator::getInstance`); outlives this table; never
    /// deleted here.
    ArrayAllocator *allocatorRef;
    /// OWN: deleted in `GalerkinElementTable::~GalerkinElementTable`.
    Chunk **chunks;
    int rowCount;
    int numberOfLiveElements;
    ReentrantLock lock;

    // Not copyable: declared, not defined
    GalerkinElementTable(const GalerkinElementTable &);
    GalerkinElementTable &operator=(const GalerkinElementTable &);

  public:
#ifdef __TURBOC__
    static const int CHUNK_BITS = 8;
#else
    static const int CHUNK_BITS = 14;
#endif
    static const int CHUNK_SIZE = 1 << CHUNK_BITS;
    static const int CHUNK_MASK = CHUNK_SIZE - 1;
#ifdef __TURBOC__
    static const int MAXIMUM_CHUNKS = 127;
#else
    static const int MAXIMUM_CHUNKS = 1 << 16;
#endif

    /// BORROW: `inAllocatorRef`: kept in attribute `allocatorRef` (see its owner); never deleted
    /// here.
    explicit GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator *inAllocatorRef);
    ~GalerkinElementTable();

    /**
    Allocates count consecutive cleared rows, without handles, and returns
    the first number
    */
    int reserve(int count);

    /** Binds the handle of a reserved row */
    /// ARENA: `elementRef`: handle of the row; owned by its parent element or by the solver; never
    /// deleted here.
    void attach(int number, GalerkinElement *elementRef);

    /** Forgets the handle of the row (its number is not reused) */
    void release(int number);

    /** @return the handle of the number, or nullptr after release */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getElement(int number) const;

    /** @return how many numbers were given */
    int size() const;

    /** @return how many rows have a handle */
    int getNumberOfLiveElements() const;

    /** @return the number of radiance coefficients of every row */
    int getCoefficientsPerElement() const;

    /// BORROW (return): attribute `radianceCellsRef`; never deleted by the caller.
    ColorRgb *getRadiance(int number) const;
    /// BORROW (return): attribute `receivedRadianceCellsRef`; never deleted by the caller.
    ColorRgb *getReceivedRadiance(int number) const;
    /** @return the un-shot radiance of the row, or nullptr when it has none */
    /// BORROW (return): attribute `unShotRadianceCellsRef`; never deleted by the caller.
    ColorRgb *getUnShotRadiance(int number) const;
    /**
    Gives (with cleared coefficients) or takes the un-shot radiance of the row;
    the coefficients are kept while the row keeps it
    */
    void setHasUnShotRadiance(int number, BOOLEAN value);

    const ColorRgb &getEd(int number) const;
    void setEd(int number, const ColorRgb &value);
    const ColorRgb &getRd(int number) const;
    void setRd(int number, const ColorRgb &value);
    double getArea(int number) const;
    void setArea(int number, double value);
    double getMinimumArea(int number) const;
    void setMinimumArea(int number, double value);
    double getBlockerSize(int number) const;
    void setBlockerSize(int number, double value);
    double getPotential(int number) const;
    void setPotential(int number, double value);
    double getReceivedPotential(int number) const;
    void setReceivedPotential(int number, double value);
    double getUnShotPotential(int number) const;
    void setUnShotPotential(int number, double value);
    double getDirectPotential(int number) const;
    void setDirectPotential(int number, double value);
    unsigned char getFlags(int number) const;
    void setFlags(int number, unsigned char value);
    char getBasisSize(int number) const;
    void setBasisSize(int number, char value);
    char getBasisUsed(int number) const;
    void setBasisUsed(int number, char value);
    int getChildNumber(int number) const;
    void setChildNumber(int number, int value);
    int getNumberOfPatches(int number) const;
    void setNumberOfPatches(int number, int value);
    int getParent(int number) const;
    void setParent(int number, int value);
    int getFirstRegularChild(int number) const;
    void setFirstRegularChild(int number, int value);
};

inline GalerkinElement *
GalerkinElementTable::getElement(int number) const {
    return chunk(number)->handleCells[number & CHUNK_MASK];
}

inline int
GalerkinElementTable::size() const {
    return rowCount;
}

inline int
GalerkinElementTable::getNumberOfLiveElements() const {
    return numberOfLiveElements;
}

inline int
GalerkinElementTable::getCoefficientsPerElement() const {
    return coefficientsPerElement;
}

inline ColorRgb *
GalerkinElementTable::getRadiance(int number) const {
    return chunk(number)->radianceCellsRef + ((long int)(number & CHUNK_MASK)) * coefficientsPerElement;
}

inline ColorRgb *
GalerkinElementTable::getReceivedRadiance(int number) const {
    return chunk(number)->receivedRadianceCellsRef + ((long int)(number & CHUNK_MASK)) * coefficientsPerElement;
}

inline ColorRgb *
GalerkinElementTable::getUnShotRadiance(int number) const {
    /// BORROW: result of `GalerkinElementTable::chunk`; valid in this function; never deleted here.
    const Chunk *rowChunkRef = chunk(number);
    if ( rowChunkRef->hasUnShotRadianceCellsRef[number & CHUNK_MASK] == 0 ) {
        return NULL;
    }
    return rowChunkRef->unShotRadianceCellsRef + ((long int)(number & CHUNK_MASK)) * coefficientsPerElement;
}

inline const ColorRgb &
GalerkinElementTable::getEd(int number) const {
    return chunk(number)->selfEmittedRadianceCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setEd(int number, const ColorRgb &value) {
    chunk(number)->selfEmittedRadianceCellsRef[number & CHUNK_MASK] = value;
}

inline const ColorRgb &
GalerkinElementTable::getRd(int number) const {
    return chunk(number)->diffuseReflectanceCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setRd(int number, const ColorRgb &value) {
    chunk(number)->diffuseReflectanceCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getArea(int number) const {
    return chunk(number)->areaCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setArea(int number, double value) {
    chunk(number)->areaCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getMinimumArea(int number) const {
    return chunk(number)->minimumAreaCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setMinimumArea(int number, double value) {
    chunk(number)->minimumAreaCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getBlockerSize(int number) const {
    return chunk(number)->blockerSizeCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setBlockerSize(int number, double value) {
    chunk(number)->blockerSizeCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getPotential(int number) const {
    return chunk(number)->potentialCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setPotential(int number, double value) {
    chunk(number)->potentialCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getReceivedPotential(int number) const {
    return chunk(number)->receivedPotentialCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setReceivedPotential(int number, double value) {
    chunk(number)->receivedPotentialCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getUnShotPotential(int number) const {
    return chunk(number)->unShotPotentialCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setUnShotPotential(int number, double value) {
    chunk(number)->unShotPotentialCellsRef[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getDirectPotential(int number) const {
    return chunk(number)->directPotentialCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setDirectPotential(int number, double value) {
    chunk(number)->directPotentialCellsRef[number & CHUNK_MASK] = value;
}

inline unsigned char
GalerkinElementTable::getFlags(int number) const {
    return ((unsigned char)(chunk(number)->flagsCellsRef[number & CHUNK_MASK]));
}

inline void
GalerkinElementTable::setFlags(int number, unsigned char value) {
    chunk(number)->flagsCellsRef[number & CHUNK_MASK] = ((char)(value));
}

inline char
GalerkinElementTable::getBasisSize(int number) const {
    return chunk(number)->basisSizeCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setBasisSize(int number, char value) {
    chunk(number)->basisSizeCellsRef[number & CHUNK_MASK] = value;
}

inline char
GalerkinElementTable::getBasisUsed(int number) const {
    return chunk(number)->basisUsedCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setBasisUsed(int number, char value) {
    chunk(number)->basisUsedCellsRef[number & CHUNK_MASK] = value;
}

inline int
GalerkinElementTable::getChildNumber(int number) const {
    return ((signed char)(chunk(number)->childNumberCellsRef[number & CHUNK_MASK]));
}

inline void
GalerkinElementTable::setChildNumber(int number, int value) {
    chunk(number)->childNumberCellsRef[number & CHUNK_MASK] = ((char)(value));
}

inline int
GalerkinElementTable::getNumberOfPatches(int number) const {
    return chunk(number)->numberOfPatchesCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setNumberOfPatches(int number, int value) {
    chunk(number)->numberOfPatchesCellsRef[number & CHUNK_MASK] = value;
}

inline int
GalerkinElementTable::getParent(int number) const {
    return chunk(number)->parentCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setParent(int number, int value) {
    chunk(number)->parentCellsRef[number & CHUNK_MASK] = value;
}

inline int
GalerkinElementTable::getFirstRegularChild(int number) const {
    return chunk(number)->firstRegularChildCellsRef[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setFirstRegularChild(int number, int value) {
    chunk(number)->firstRegularChildCellsRef[number & CHUNK_MASK] = value;
}

inline GalerkinElementTable::Chunk *
GalerkinElementTable::chunk(int number) const {
    return chunks[number >> CHUNK_BITS];
}

#endif
