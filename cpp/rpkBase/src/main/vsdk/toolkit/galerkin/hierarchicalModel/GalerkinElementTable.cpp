#include <new>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinElementTable::GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator *inAllocator):
    coefficientsPerElement(inCoefficientsPerElement),
    allocator(inAllocator),
    chunks(new Chunk *[MAXIMUM_CHUNKS]()),
    rowCount(0),
    liveCount(0),
    lock()
{
}

GalerkinElementTable::~GalerkinElementTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != nullptr; i++ ) {
        delete[] chunks[i]->handleCells;
        delete chunks[i];
    }
    delete[] chunks;
}

/**
Allocates the column of count colors and builds the ColorRgb objects over its
doubles
*/
ColorRgb *
GalerkinElementTable::allocateColors(java::ArrayList<double> &column, long int count) {
    allocator->allocateFloat64(column, count * 3);
    double *cells = ArrayListStorage::data(column);
    for ( long int i = 0; i < count; i++ ) {
        new (cells + 3 * i) ColorRgb();
    }
    return reinterpret_cast<ColorRgb *>(cells);
}

GalerkinElementTable::Chunk *
GalerkinElementTable::newChunk() {
    Chunk *result = new Chunk();
    const long int coefficientCells = static_cast<long int>(CHUNK_SIZE) * coefficientsPerElement;
    result->radianceCells = allocateColors(result->radiance, coefficientCells);
    result->receivedRadianceCells = allocateColors(result->receivedRadiance, coefficientCells);
    result->unShotRadianceCells = nullptr;
    result->edCells = allocateColors(result->ed, CHUNK_SIZE);
    result->rdCells = allocateColors(result->rd, CHUNK_SIZE);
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
    result->areaCells = ArrayListStorage::data(result->area);
    result->minimumAreaCells = ArrayListStorage::data(result->minimumArea);
    result->blockerSizeCells = ArrayListStorage::data(result->blockerSize);
    result->potentialCells = ArrayListStorage::data(result->potential);
    result->receivedPotentialCells = ArrayListStorage::data(result->receivedPotential);
    result->unShotPotentialCells = ArrayListStorage::data(result->unShotPotential);
    result->directPotentialCells = ArrayListStorage::data(result->directPotential);
    result->flagsCells = ArrayListStorage::data(result->flags);
    result->basisSizeCells = ArrayListStorage::data(result->basisSize);
    result->basisUsedCells = ArrayListStorage::data(result->basisUsed);
    result->childNumberCells = ArrayListStorage::data(result->childNumber);
    result->hasUnShotRadianceCells = ArrayListStorage::data(result->hasUnShotRadiance);
    result->numberOfPatchesCells = ArrayListStorage::data(result->numberOfPatches);
    result->parentCells = ArrayListStorage::data(result->parent);
    result->firstRegularChildCells = ArrayListStorage::data(result->firstRegularChild);
    result->handleCells = new GalerkinElement *[CHUNK_SIZE]();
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
        if ( chunks[chunkIndex] == nullptr ) {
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
    liveCount++;
}

void
GalerkinElementTable::release(int number) {
    ReentrantLockGuard guard(lock);
    if ( number >= 0 && number < rowCount && chunk(number)->handleCells[number & CHUNK_MASK] != nullptr ) {
        chunk(number)->handleCells[number & CHUNK_MASK] = nullptr;
        liveCount--;
    }
}

void
GalerkinElementTable::setHasUnShotRadiance(int number, bool value) {
    Chunk *rowChunk = chunk(number);
    const int index = number & CHUNK_MASK;
    if ( !value ) {
        rowChunk->hasUnShotRadianceCells[index] = 0;
        return;
    }
    {
        ReentrantLockGuard guard(lock);
        if ( rowChunk->unShotRadianceCells == nullptr ) {
            rowChunk->unShotRadianceCells = allocateColors(
                rowChunk->unShotRadiance, static_cast<long int>(CHUNK_SIZE) * coefficientsPerElement);
        }
    }
    if ( rowChunk->hasUnShotRadianceCells[index] == 0 ) {
        ColorRgb *coefficients = rowChunk->unShotRadianceCells + static_cast<long int>(index) * coefficientsPerElement;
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
    rowChunk->edCells[index] = ColorRgb();
    rowChunk->rdCells[index] = ColorRgb();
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
    rowChunk->handleCells[index] = nullptr;
}
