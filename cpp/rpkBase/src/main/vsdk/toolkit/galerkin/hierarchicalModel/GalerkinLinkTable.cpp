#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinLinkTable::GalerkinLinkTable(
    int inCoefficientsPerLink,
    const GalerkinElementTable *inElements,
    ArrayAllocator *inAllocator):
    coefficientsPerLink(inCoefficientsPerLink),
    elements(inElements),
    allocator(inAllocator),
    chunks(new Chunk *[MAXIMUM_CHUNKS]()),
    rowCount(0),
    freeRows(),
    lock()
{
}

GalerkinLinkTable::~GalerkinLinkTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != nullptr; i++ ) {
        delete[] chunks[i]->links;
        delete chunks[i];
    }
    delete[] chunks;
}

Interaction *
GalerkinLinkTable::allocate() {
    ReentrantLockGuard guard(lock);
    int row;
    if ( !freeRows.isEmpty() ) {
        row = freeRows.get(freeRows.size() - 1);
        freeRows.remove(freeRows.size() - 1);
    } else {
        row = rowCount;
        const int chunkIndex = row >> CHUNK_BITS;
        if ( chunkIndex >= MAXIMUM_CHUNKS ) {
            Logger::reportMessage("GalerkinLinkTable", Logger::FATAL_ERROR, "allocate", "Too many Galerkin links");
        }
        if ( chunks[chunkIndex] == nullptr ) {
            Chunk *newChunk = new Chunk();
            allocator->allocateInt32(newChunk->receiver, CHUNK_SIZE);
            allocator->allocateInt32(newChunk->source, CHUNK_SIZE);
            allocator->allocateFloat64(newChunk->coefficients, static_cast<long int>(CHUNK_SIZE) * coefficientsPerLink);
            allocator->allocateFloat64(newChunk->deltaK, CHUNK_SIZE);
            allocator->allocateUint8(newChunk->visibility, CHUNK_SIZE);
            allocator->allocateUint8(newChunk->receiverBasisSize, CHUNK_SIZE);
            allocator->allocateUint8(newChunk->sourceBasisSize, CHUNK_SIZE);
            allocator->allocateUint8(newChunk->receiverCubatureSize, CHUNK_SIZE);
            newChunk->receiverCells = ArrayListStorage::data(newChunk->receiver);
            newChunk->sourceCells = ArrayListStorage::data(newChunk->source);
            newChunk->coefficientCells = ArrayListStorage::data(newChunk->coefficients);
            newChunk->deltaKCells = ArrayListStorage::data(newChunk->deltaK);
            newChunk->visibilityCells = ArrayListStorage::data(newChunk->visibility);
            newChunk->receiverBasisSizeCells = ArrayListStorage::data(newChunk->receiverBasisSize);
            newChunk->sourceBasisSizeCells = ArrayListStorage::data(newChunk->sourceBasisSize);
            newChunk->receiverCubatureSizeCells = ArrayListStorage::data(newChunk->receiverCubatureSize);
            newChunk->links = new Interaction[CHUNK_SIZE];
            const int firstRow = chunkIndex << CHUNK_BITS;
            for ( int i = 0; i < CHUNK_SIZE; i++ ) {
                newChunk->links[i].attach(this, firstRow + i);
            }
            chunks[chunkIndex] = newChunk;
        }
        rowCount++;
    }
    clearRow(row);
    return getLink(row);
}

void
GalerkinLinkTable::release(Interaction *link) {
    ReentrantLockGuard guard(lock);
    freeRows.add(link->getRow());
}

Interaction *
GalerkinLinkTable::getLink(int row) const {
    return &chunk(row)->links[row & CHUNK_MASK];
}

void
GalerkinLinkTable::clearRow(int row) {
    Chunk *rowChunk = chunk(row);
    const int index = row & CHUNK_MASK;
    rowChunk->receiverCells[index] = -1;
    rowChunk->sourceCells[index] = -1;
    double *coefficients = getCoefficients(row);
    for ( int i = 0; i < coefficientsPerLink; i++ ) {
        coefficients[i] = 0.0;
    }
    rowChunk->deltaKCells[index] = 0.0;
    rowChunk->visibilityCells[index] = 0;
    rowChunk->receiverBasisSizeCells[index] = 0;
    rowChunk->sourceBasisSizeCells[index] = 0;
    rowChunk->receiverCubatureSizeCells[index] = 0;
}
