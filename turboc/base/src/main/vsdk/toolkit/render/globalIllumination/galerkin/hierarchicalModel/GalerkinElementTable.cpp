// Placement new, to build the colors over the double columns; Turbo C++ 3.0
// is not given it (see allocateColors)
#ifndef __TURBOC__
#include <new>
#endif

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinElementTable::GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator *inAllocator):
    coefficientsPerElement(inCoefficientsPerElement),
    allocator(inAllocator),
    chunks(NULL),
    rowCount(0),
    numberOfLiveElements(0),
    lock()
{
    chunks = new Chunk *[MAXIMUM_CHUNKS];
    for ( int i = 0; i < MAXIMUM_CHUNKS; i++ ) {
        chunks[i] = NULL;
    }
}

GalerkinElementTable::~GalerkinElementTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != NULL; i++ ) {
        delete[] chunks[i]->handleCells;
        delete chunks[i];
    }
    delete[] chunks;
}

/**
Allocates the column of count colors and builds the ColorRgb objects
over its doubles.

Turbo C++ port note: Turbo C++ 3.0 is not given placement new; there the
column is only cast. ColorRgb is three doubles without virtual
functions and its default constructor sets them to zero, which the allocator
already did, so the cast cells hold the same value as the constructed ones.
*/
ColorRgb *
GalerkinElementTable::allocateColors(ArrayList<double> &column, long int count) {
    allocator->allocateFloat64(column, count * 3);
    double *cells = ArrayListStorage<double>::data(column);
#ifndef __TURBOC__
    for ( long int i = 0; i < count; i++ ) {
        new (cells + 3 * i) ColorRgb();
    }
#endif
    return (ColorRgb *)(cells);
}

GalerkinElementTable::Chunk *
GalerkinElementTable::newChunk() {
    Chunk *result = new Chunk();
    const long int coefficientCells = ((long int)(CHUNK_SIZE)) * coefficientsPerElement;
    result->radianceCells = allocateColors(result->radiance, coefficientCells);
    result->receivedRadianceCells = allocateColors(result->receivedRadiance, coefficientCells);
    result->unShotRadianceCells = NULL;
    result->selfEmittedRadianceCells = allocateColors(result->selfEmittedRadiance, CHUNK_SIZE);
    result->diffuseReflectanceCells = allocateColors(result->diffuseReflectance, CHUNK_SIZE);
    allocator->allocateFloat64(result->area, CHUNK_SIZE);
    allocator->allocateFloat64(result->minimumArea, CHUNK_SIZE);
    allocator->allocateFloat64(result->blockerSize, CHUNK_SIZE);
    allocator->allocateFloat64(result->potential, CHUNK_SIZE);
    allocator->allocateFloat64(result->receivedPotential, CHUNK_SIZE);
    allocator->allocateFloat64(result->unShotPotential, CHUNK_SIZE);
    allocator->allocateFloat64(result->directPotential, CHUNK_SIZE);
    allocator->allocateUint8(result->flags, CHUNK_SIZE);
    allocator->allocateUint8(result->basisSize, CHUNK_SIZE);
    allocator->allocateUint8(result->basisUsed, CHUNK_SIZE);
    allocator->allocateUint8(result->childNumber, CHUNK_SIZE);
    allocator->allocateUint8(result->hasUnShotRadiance, CHUNK_SIZE);
    allocator->allocateInt32(result->numberOfPatches, CHUNK_SIZE);
    allocator->allocateInt32(result->parent, CHUNK_SIZE);
    allocator->allocateInt32(result->firstRegularChild, CHUNK_SIZE);
    result->areaCells = ArrayListStorage<double>::data(result->area);
    result->minimumAreaCells = ArrayListStorage<double>::data(result->minimumArea);
    result->blockerSizeCells = ArrayListStorage<double>::data(result->blockerSize);
    result->potentialCells = ArrayListStorage<double>::data(result->potential);
    result->receivedPotentialCells = ArrayListStorage<double>::data(result->receivedPotential);
    result->unShotPotentialCells = ArrayListStorage<double>::data(result->unShotPotential);
    result->directPotentialCells = ArrayListStorage<double>::data(result->directPotential);
    result->flagsCells = ArrayListStorage<char>::data(result->flags);
    result->basisSizeCells = ArrayListStorage<char>::data(result->basisSize);
    result->basisUsedCells = ArrayListStorage<char>::data(result->basisUsed);
    result->childNumberCells = ArrayListStorage<char>::data(result->childNumber);
    result->hasUnShotRadianceCells = ArrayListStorage<char>::data(result->hasUnShotRadiance);
    result->numberOfPatchesCells = ArrayListStorage<int>::data(result->numberOfPatches);
    result->parentCells = ArrayListStorage<int>::data(result->parent);
    result->firstRegularChildCells = ArrayListStorage<int>::data(result->firstRegularChild);
    result->handleCells = new GalerkinElement *[CHUNK_SIZE];
    for ( int i = 0; i < CHUNK_SIZE; i++ ) {
        result->handleCells[i] = NULL;
    }
    return result;
}

int
GalerkinElementTable::reserve(int count) {
    ReentrantLockGuard guard(lock);
    const int first = rowCount;
    for ( int i = 0; i < count; i++ ) {
        const int number = rowCount;
        const int chunkIndex = number >> CHUNK_BITS;
        if ( chunkIndex >= MAXIMUM_CHUNKS ) {
            Logger::reportMessage("GalerkinElementTable", Logger::FATAL_ERROR, "reserve", "Too many Galerkin elements");
        }
        if ( chunks[chunkIndex] == NULL ) {
            chunks[chunkIndex] = newChunk();
        }
        rowCount++;
        clearRow(number);
    }
    return first;
}

void
GalerkinElementTable::attach(int number, GalerkinElement *element) {
    ReentrantLockGuard guard(lock);
    chunk(number)->handleCells[number & CHUNK_MASK] = element;
    numberOfLiveElements++;
}

void
GalerkinElementTable::release(int number) {
    ReentrantLockGuard guard(lock);
    if ( number >= 0 && number < rowCount && chunk(number)->handleCells[number & CHUNK_MASK] != NULL ) {
        chunk(number)->handleCells[number & CHUNK_MASK] = NULL;
        numberOfLiveElements--;
    }
}

void
GalerkinElementTable::setHasUnShotRadiance(int number, BOOLEAN value) {
    Chunk *rowChunk = chunk(number);
    const int index = number & CHUNK_MASK;
    if ( !value ) {
        rowChunk->hasUnShotRadianceCells[index] = 0;
        return;
    }
    {
        ReentrantLockGuard guard(lock);
        if ( rowChunk->unShotRadianceCells == NULL ) {
            rowChunk->unShotRadianceCells = allocateColors(
                rowChunk->unShotRadiance, ((long int)(CHUNK_SIZE)) * coefficientsPerElement);
        }
    }
    if ( rowChunk->hasUnShotRadianceCells[index] == 0 ) {
        ColorRgb *coefficients = rowChunk->unShotRadianceCells + ((long int)(index)) * coefficientsPerElement;
        for ( int i = 0; i < coefficientsPerElement; i++ ) {
            coefficients[i] = ColorRgb();
        }
        rowChunk->hasUnShotRadianceCells[index] = 1;
    }
}

void
GalerkinElementTable::clearRow(int number) {
    Chunk *rowChunk = chunk(number);
    const int index = number & CHUNK_MASK;
    ColorRgb *radiance = getRadiance(number);
    ColorRgb *receivedRadiance = getReceivedRadiance(number);
    for ( int i = 0; i < coefficientsPerElement; i++ ) {
        radiance[i] = ColorRgb();
        receivedRadiance[i] = ColorRgb();
    }
    rowChunk->selfEmittedRadianceCells[index] = ColorRgb();
    rowChunk->diffuseReflectanceCells[index] = ColorRgb();
    rowChunk->areaCells[index] = 0.0;
    rowChunk->minimumAreaCells[index] = 0.0;
    rowChunk->blockerSizeCells[index] = 0.0;
    rowChunk->potentialCells[index] = 0.0;
    rowChunk->receivedPotentialCells[index] = 0.0;
    rowChunk->unShotPotentialCells[index] = 0.0;
    rowChunk->directPotentialCells[index] = 0.0;
    rowChunk->flagsCells[index] = 0;
    rowChunk->basisSizeCells[index] = 0;
    rowChunk->basisUsedCells[index] = 0;
    rowChunk->childNumberCells[index] = 0;
    rowChunk->hasUnShotRadianceCells[index] = 0;
    rowChunk->numberOfPatchesCells[index] = 0;
    rowChunk->parentCells[index] = -1;
    rowChunk->firstRegularChildCells[index] = -1;
    rowChunk->handleCells[index] = NULL;
}
