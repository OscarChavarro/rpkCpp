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
*/
class GalerkinElementTable {
  public:
    static constexpr int CHUNK_BITS = 14;
    static constexpr int CHUNK_SIZE = 1 << CHUNK_BITS;
    static constexpr int CHUNK_MASK = CHUNK_SIZE - 1;
    static constexpr int MAXIMUM_CHUNKS = 1 << 16;

    explicit GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator *inAllocator);
    ~GalerkinElementTable();
    GalerkinElementTable(const GalerkinElementTable &) = delete;
    GalerkinElementTable &operator=(const GalerkinElementTable &) = delete;

    /**
    Allocates count consecutive cleared rows, without handles, and returns
    the first number
    */
    int reserve(int count);

    /** Binds the handle of a reserved row */
    void attach(int number, GalerkinElement *element);

    /** Forgets the handle of the row (its number is not reused) */
    void release(int number);

    /** @return the handle of the number, or nullptr after release */
    GalerkinElement *getElement(int number) const {
        return chunk(number)->handleCells[number & CHUNK_MASK];
    }

    /** @return how many numbers were given */
    int size() const {
        return rowCount;
    }

    /** @return how many rows have a handle */
    int getNumberOfLiveElements() const {
        return liveCount;
    }

    /** @return the number of radiance coefficients of every row */
    int getCoefficientsPerElement() const {
        return coefficientsPerElement;
    }

    ColorRgb *getRadiance(int number) const {
        return chunk(number)->radianceCells + static_cast<long int>(number & CHUNK_MASK) * coefficientsPerElement;
    }
    ColorRgb *getReceivedRadiance(int number) const {
        return chunk(number)->receivedRadianceCells + static_cast<long int>(number & CHUNK_MASK) * coefficientsPerElement;
    }
    /** @return the un-shot radiance of the row, or nullptr when it has none */
    ColorRgb *getUnShotRadiance(int number) const {
        const Chunk *rowChunk = chunk(number);
        if ( rowChunk->hasUnShotRadianceCells[number & CHUNK_MASK] == 0 ) {
            return nullptr;
        }
        return rowChunk->unShotRadianceCells + static_cast<long int>(number & CHUNK_MASK) * coefficientsPerElement;
    }
    /**
    Gives (with cleared coefficients) or takes the un-shot radiance of the row;
    the coefficients are kept while the row keeps it
    */
    void setHasUnShotRadiance(int number, bool value);

    const ColorRgb &getEd(int number) const { return chunk(number)->edCells[number & CHUNK_MASK]; }
    void setEd(int number, const ColorRgb &value) { chunk(number)->edCells[number & CHUNK_MASK] = value; }
    const ColorRgb &getRd(int number) const { return chunk(number)->rdCells[number & CHUNK_MASK]; }
    void setRd(int number, const ColorRgb &value) { chunk(number)->rdCells[number & CHUNK_MASK] = value; }
    double getArea(int number) const { return chunk(number)->areaCells[number & CHUNK_MASK]; }
    void setArea(int number, double value) { chunk(number)->areaCells[number & CHUNK_MASK] = value; }
    double getMinimumArea(int number) const { return chunk(number)->minimumAreaCells[number & CHUNK_MASK]; }
    void setMinimumArea(int number, double value) { chunk(number)->minimumAreaCells[number & CHUNK_MASK] = value; }
    double getBlockerSize(int number) const { return chunk(number)->blockerSizeCells[number & CHUNK_MASK]; }
    void setBlockerSize(int number, double value) { chunk(number)->blockerSizeCells[number & CHUNK_MASK] = value; }
    double getPotential(int number) const { return chunk(number)->potentialCells[number & CHUNK_MASK]; }
    void setPotential(int number, double value) { chunk(number)->potentialCells[number & CHUNK_MASK] = value; }
    double getReceivedPotential(int number) const { return chunk(number)->receivedPotentialCells[number & CHUNK_MASK]; }
    void setReceivedPotential(int number, double value) { chunk(number)->receivedPotentialCells[number & CHUNK_MASK] = value; }
    double getUnShotPotential(int number) const { return chunk(number)->unShotPotentialCells[number & CHUNK_MASK]; }
    void setUnShotPotential(int number, double value) { chunk(number)->unShotPotentialCells[number & CHUNK_MASK] = value; }
    double getDirectPotential(int number) const { return chunk(number)->directPotentialCells[number & CHUNK_MASK]; }
    void setDirectPotential(int number, double value) { chunk(number)->directPotentialCells[number & CHUNK_MASK] = value; }
    unsigned char getFlags(int number) const { return static_cast<unsigned char>(chunk(number)->flagsCells[number & CHUNK_MASK]); }
    void setFlags(int number, unsigned char value) { chunk(number)->flagsCells[number & CHUNK_MASK] = static_cast<char>(value); }
    char getBasisSize(int number) const { return chunk(number)->basisSizeCells[number & CHUNK_MASK]; }
    void setBasisSize(int number, char value) { chunk(number)->basisSizeCells[number & CHUNK_MASK] = value; }
    char getBasisUsed(int number) const { return chunk(number)->basisUsedCells[number & CHUNK_MASK]; }
    void setBasisUsed(int number, char value) { chunk(number)->basisUsedCells[number & CHUNK_MASK] = value; }
    int getChildNumber(int number) const { return static_cast<signed char>(chunk(number)->childNumberCells[number & CHUNK_MASK]); }
    void setChildNumber(int number, int value) { chunk(number)->childNumberCells[number & CHUNK_MASK] = static_cast<char>(value); }
    int getNumberOfPatches(int number) const { return chunk(number)->numberOfPatchesCells[number & CHUNK_MASK]; }
    void setNumberOfPatches(int number, int value) { chunk(number)->numberOfPatchesCells[number & CHUNK_MASK] = value; }
    int getParent(int number) const { return chunk(number)->parentCells[number & CHUNK_MASK]; }
    void setParent(int number, int value) { chunk(number)->parentCells[number & CHUNK_MASK] = value; }
    int getFirstRegularChild(int number) const { return chunk(number)->firstRegularChildCells[number & CHUNK_MASK]; }
    void setFirstRegularChild(int number, int value) { chunk(number)->firstRegularChildCells[number & CHUNK_MASK] = value; }

  private:
    class Chunk {
      public:
        java::ArrayList<double> radiance;
        java::ArrayList<double> receivedRadiance;
        java::ArrayList<double> unShotRadiance; // Empty until a row asks for it
        java::ArrayList<double> ed;
        java::ArrayList<double> rd;
        java::ArrayList<double> area;
        java::ArrayList<double> minimumArea;
        java::ArrayList<double> blockerSize;
        java::ArrayList<double> potential;
        java::ArrayList<double> receivedPotential;
        java::ArrayList<double> unShotPotential;
        java::ArrayList<double> directPotential;
        java::ArrayList<char> flags;
        java::ArrayList<char> basisSize;
        java::ArrayList<char> basisUsed;
        java::ArrayList<char> childNumber;
        java::ArrayList<char> hasUnShotRadiance;
        java::ArrayList<int> numberOfPatches;
        java::ArrayList<int> parent;
        java::ArrayList<int> firstRegularChild;
        // The cells of the columns (data() of the lists, which never grow);
        // the color columns hold ColorRgb objects built over their doubles
        ColorRgb *radianceCells;
        ColorRgb *receivedRadianceCells;
        ColorRgb *unShotRadianceCells;
        ColorRgb *edCells;
        ColorRgb *rdCells;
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

    Chunk *chunk(int number) const {
        return chunks[number >> CHUNK_BITS];
    }

    ColorRgb *allocateColors(java::ArrayList<double> &column, long int count);
    Chunk *newChunk();
    void clearRow(int number);

    const int coefficientsPerElement;
    ArrayAllocator *allocator;
    Chunk **chunks;
    int rowCount;
    int liveCount;
    java::ReentrantLock lock;
};

#endif
