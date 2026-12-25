#include <string.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinLinkTable::GalerkinLinkTable(
    int inCoefficientsPerLink,
    const GalerkinElementTable *inElementsRef,
    ArrayAllocator *inAllocatorRef):
    coefficientsPerLink(inCoefficientsPerLink),
    elementsRef(inElementsRef),
    allocatorRef(inAllocatorRef),
    chunks(NULL),
    rowCount(0),
    freeRows(),
    lock()
{
    memset(isolationBefore, 0, sizeof(isolationBefore));
    memset(isolationAfter, 0, sizeof(isolationAfter));
    chunks = new Chunk *[MAXIMUM_CHUNKS];
    for ( int i = 0; i < MAXIMUM_CHUNKS; i++ ) {
        chunks[i] = NULL;
    }
}

GalerkinLinkTable::~GalerkinLinkTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != NULL; i++ ) {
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
        if ( chunks[chunkIndex] == NULL ) {
            /// OWN: new chunk; ownership passes to `chunks`; deleted in the destructor of the
            /// table.
            Chunk *newChunk = new Chunk();
            allocatorRef->allocateInt32(newChunk->receiver, CHUNK_SIZE);
            allocatorRef->allocateInt32(newChunk->source, CHUNK_SIZE);
            allocatorRef->allocateFloat64(newChunk->coefficients, ((long int)(CHUNK_SIZE)) * coefficientsPerLink);
            allocatorRef->allocateFloat64(newChunk->deltaK, CHUNK_SIZE);
            allocatorRef->allocateUint8(newChunk->visibility, CHUNK_SIZE);
            allocatorRef->allocateUint8(newChunk->receiverBasisSize, CHUNK_SIZE);
            allocatorRef->allocateUint8(newChunk->sourceBasisSize, CHUNK_SIZE);
            allocatorRef->allocateUint8(newChunk->receiverCubatureSize, CHUNK_SIZE);
            newChunk->receiverCellsRef = ArrayListStorage<int>::data(newChunk->receiver);
            newChunk->sourceCellsRef = ArrayListStorage<int>::data(newChunk->source);
            newChunk->coefficientCellsRef = ArrayListStorage<double>::data(newChunk->coefficients);
            newChunk->deltaKCellsRef = ArrayListStorage<double>::data(newChunk->deltaK);
            newChunk->visibilityCellsRef = ArrayListStorage<char>::data(newChunk->visibility);
            newChunk->receiverBasisSizeCellsRef = ArrayListStorage<char>::data(newChunk->receiverBasisSize);
            newChunk->sourceBasisSizeCellsRef = ArrayListStorage<char>::data(newChunk->sourceBasisSize);
            newChunk->receiverCubatureSizeCellsRef = ArrayListStorage<char>::data(newChunk->receiverCubatureSize);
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
GalerkinLinkTable::release(Interaction *linkRef) {
    ReentrantLockGuard guard(lock);
    freeRows.add(linkRef->getRow());
}

Interaction *
GalerkinLinkTable::getLink(int row) const {
    return &chunk(row)->links[row & CHUNK_MASK];
}

void
GalerkinLinkTable::clearRow(int row) {
    /// BORROW: result of `GalerkinLinkTable::chunk`; valid in this function; never deleted here.
    Chunk *rowChunkRef = chunk(row);
    const int index = row & CHUNK_MASK;
    rowChunkRef->receiverCellsRef[index] = -1;
    rowChunkRef->sourceCellsRef[index] = -1;
    /// BORROW: result of `GalerkinLinkTable::getCoefficients`; valid in this function; never
    /// deleted here.
    double *coefficientsRef = getCoefficients(row);
    for ( int i = 0; i < coefficientsPerLink; i++ ) {
        coefficientsRef[i] = 0.0;
    }
    rowChunkRef->deltaKCellsRef[index] = 0.0;
    rowChunkRef->visibilityCellsRef[index] = 0;
    rowChunkRef->receiverBasisSizeCellsRef[index] = 0;
    rowChunkRef->sourceBasisSizeCellsRef[index] = 0;
    rowChunkRef->receiverCubatureSizeCellsRef[index] = 0;
}
