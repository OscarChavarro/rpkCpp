#ifndef __GALERKIN_ELEMENT_TABLE__
#define __GALERKIN_ELEMENT_TABLE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/color/ColorRgbMutable.h"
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

Turbo C++ port note: the colors are ColorRgbMutable, the port's radiance
type (three doubles, like the cpp port's ColorRgb). This port has no
threads; on DOS VITRAL's `ReentrantLock` is single threaded (no-op
mutexes), and the lock is kept to follow the cpp port. Under Turbo C++ 3.0
(large model, 16 bit `int`, at most 64 KB per allocation) a chunk holds 256
rows, so that its radiance columns stay below 64 KB for the cubic basis
(256 rows of 10 colors of 24 bytes, 61440 bytes), and the directory 127
chunks, so that every number fits in an `int`; the other builds take the cpp
port's sizes. Numbers are given in the same order with any chunk size.
*/
class GalerkinElementTable {
  private:
    GalerkinElementTable(const GalerkinElementTable &other);
    GalerkinElementTable &operator=(const GalerkinElementTable &other);

    class Chunk {
  public:
        ArrayList<double> radiance;
        ArrayList<double> receivedRadiance;
        ArrayList<double> unShotRadiance; // Empty until a row asks for it
        ArrayList<double> ed;
        ArrayList<double> rd;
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
        // the color columns hold ColorRgbMutable objects built over their doubles
        ColorRgbMutable *radianceCells;
        ColorRgbMutable *receivedRadianceCells;
        ColorRgbMutable *unShotRadianceCells;
        ColorRgbMutable *edCells;
        ColorRgbMutable *rdCells;
        double *areaCells;
        double *minimumAreaCells;
        double *blockerSizeCells;
        double *potentialCells;
        double *receivedPotentialCells;
        double *unShotPotentialCells;
        double *directPotentialCells;
        char *flagsCells;
        char *basisSizeCells;
        char *basisUsedCells;
        char *childNumberCells;
        char *hasUnShotRadianceCells;
        int *numberOfPatchesCells;
        int *parentCells;
        int *firstRegularChildCells;
        GalerkinElement **handleCells;
};

    Chunk *chunk(int number) const;

    ColorRgbMutable *allocateColors(ArrayList<double> &column, long int count);
    Chunk *newChunk();
    void clearRow(int number);

    const int coefficientsPerElement;
    ArrayAllocator *allocator;
    Chunk **chunks;
    int rowCount;
    int liveCount;
    ReentrantLock lock;

  public:
#ifdef __TURBOC__
    static const int CHUNK_BITS = 8;
    static const int CHUNK_SIZE = 1 << 8;
    static const int CHUNK_MASK = (1 << 8) - 1;
    static const int MAXIMUM_CHUNKS = 127;
#else
    static const int CHUNK_BITS = 14;
    static const int CHUNK_SIZE = 1 << 14;
    static const int CHUNK_MASK = (1 << 14) - 1;
    static const int MAXIMUM_CHUNKS = 1 << 16;
#endif

    explicit GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator *inAllocator);
    ~GalerkinElementTable();

    /**
    Allocates count consecutive cleared rows, without handles, and returns
    the first number
    */
    int reserve(int count);

    /** Binds the handle of a reserved row */
    void attach(int number, GalerkinElement *element);

    /** Forgets the handle of the row (its number is not reused) */
    void release(int number);

    /** @return the handle of the number, or NULL after release */
    GalerkinElement *getElement(int number) const;

    /** @return how many numbers were given */
    int size() const;

    /** @return how many rows have a handle */
    int getNumberOfLiveElements() const;

    /** @return the number of radiance coefficients of every row */
    int getCoefficientsPerElement() const;

    ColorRgbMutable *getRadiance(int number) const;
    ColorRgbMutable *getReceivedRadiance(int number) const;
    /** @return the un-shot radiance of the row, or NULL when it has none */
    ColorRgbMutable *getUnShotRadiance(int number) const;
    /**
    Gives (with cleared coefficients) or takes the un-shot radiance of the row;
    the coefficients are kept while the row keeps it
    */
    void setHasUnShotRadiance(int number, bool value);

    const ColorRgbMutable &getEd(int number) const;
    void setEd(int number, const ColorRgbMutable &value);
    const ColorRgbMutable &getRd(int number) const;
    void setRd(int number, const ColorRgbMutable &value);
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
    return liveCount;
}

inline int
GalerkinElementTable::getCoefficientsPerElement() const {
    return coefficientsPerElement;
}

inline ColorRgbMutable *
GalerkinElementTable::getRadiance(int number) const {
    return chunk(number)->radianceCells + (long int)(number & CHUNK_MASK) * coefficientsPerElement;
}

inline ColorRgbMutable *
GalerkinElementTable::getReceivedRadiance(int number) const {
    return chunk(number)->receivedRadianceCells + (long int)(number & CHUNK_MASK) * coefficientsPerElement;
}

inline ColorRgbMutable *
GalerkinElementTable::getUnShotRadiance(int number) const {
    const Chunk *rowChunk = chunk(number);
    if ( rowChunk->hasUnShotRadianceCells[number & CHUNK_MASK] == 0 ) {
        return NULL;
    }
    return rowChunk->unShotRadianceCells + (long int)(number & CHUNK_MASK) * coefficientsPerElement;
}

inline const ColorRgbMutable &
GalerkinElementTable::getEd(int number) const {
    return chunk(number)->edCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setEd(int number, const ColorRgbMutable &value) {
    chunk(number)->edCells[number & CHUNK_MASK] = value;
}

inline const ColorRgbMutable &
GalerkinElementTable::getRd(int number) const {
    return chunk(number)->rdCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setRd(int number, const ColorRgbMutable &value) {
    chunk(number)->rdCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getArea(int number) const {
    return chunk(number)->areaCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setArea(int number, double value) {
    chunk(number)->areaCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getMinimumArea(int number) const {
    return chunk(number)->minimumAreaCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setMinimumArea(int number, double value) {
    chunk(number)->minimumAreaCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getBlockerSize(int number) const {
    return chunk(number)->blockerSizeCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setBlockerSize(int number, double value) {
    chunk(number)->blockerSizeCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getPotential(int number) const {
    return chunk(number)->potentialCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setPotential(int number, double value) {
    chunk(number)->potentialCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getReceivedPotential(int number) const {
    return chunk(number)->receivedPotentialCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setReceivedPotential(int number, double value) {
    chunk(number)->receivedPotentialCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getUnShotPotential(int number) const {
    return chunk(number)->unShotPotentialCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setUnShotPotential(int number, double value) {
    chunk(number)->unShotPotentialCells[number & CHUNK_MASK] = value;
}

inline double
GalerkinElementTable::getDirectPotential(int number) const {
    return chunk(number)->directPotentialCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setDirectPotential(int number, double value) {
    chunk(number)->directPotentialCells[number & CHUNK_MASK] = value;
}

inline unsigned char
GalerkinElementTable::getFlags(int number) const {
    return (unsigned char)(chunk(number)->flagsCells[number & CHUNK_MASK]);
}

inline void
GalerkinElementTable::setFlags(int number, unsigned char value) {
    chunk(number)->flagsCells[number & CHUNK_MASK] = (char)(value);
}

inline char
GalerkinElementTable::getBasisSize(int number) const {
    return chunk(number)->basisSizeCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setBasisSize(int number, char value) {
    chunk(number)->basisSizeCells[number & CHUNK_MASK] = value;
}

inline char
GalerkinElementTable::getBasisUsed(int number) const {
    return chunk(number)->basisUsedCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setBasisUsed(int number, char value) {
    chunk(number)->basisUsedCells[number & CHUNK_MASK] = value;
}

inline int
GalerkinElementTable::getChildNumber(int number) const {
    return (signed char)(chunk(number)->childNumberCells[number & CHUNK_MASK]);
}

inline void
GalerkinElementTable::setChildNumber(int number, int value) {
    chunk(number)->childNumberCells[number & CHUNK_MASK] = (char)(value);
}

inline int
GalerkinElementTable::getNumberOfPatches(int number) const {
    return chunk(number)->numberOfPatchesCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setNumberOfPatches(int number, int value) {
    chunk(number)->numberOfPatchesCells[number & CHUNK_MASK] = value;
}

inline int
GalerkinElementTable::getParent(int number) const {
    return chunk(number)->parentCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setParent(int number, int value) {
    chunk(number)->parentCells[number & CHUNK_MASK] = value;
}

inline int
GalerkinElementTable::getFirstRegularChild(int number) const {
    return chunk(number)->firstRegularChildCells[number & CHUNK_MASK];
}

inline void
GalerkinElementTable::setFirstRegularChild(int number, int value) {
    chunk(number)->firstRegularChildCells[number & CHUNK_MASK] = value;
}

inline GalerkinElementTable::Chunk *
GalerkinElementTable::chunk(int number) const {
    return chunks[number >> CHUNK_BITS];
}

#endif
