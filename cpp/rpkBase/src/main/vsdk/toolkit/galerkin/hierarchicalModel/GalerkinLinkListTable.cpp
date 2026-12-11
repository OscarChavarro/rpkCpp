#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinLinkListTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinLinkListTable::GalerkinLinkListTable(ArrayAllocator *inAllocator):
    allocator(inAllocator),
    chunks(new Chunk *[MAXIMUM_CHUNKS]()),
    segmentChunks(),
    segmentCount(),
    freeSegments(),
    lock()
{
    for ( int k = MINIMUM_CLASS; k <= MAXIMUM_CLASS; k++ ) {
        segmentChunks[k] = new SegmentChunk *[MAXIMUM_SEGMENT_CHUNKS]();
    }
}

GalerkinLinkListTable::~GalerkinLinkListTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != nullptr; i++ ) {
        delete chunks[i];
    }
    delete[] chunks;
    for ( int k = MINIMUM_CLASS; k <= MAXIMUM_CLASS; k++ ) {
        for ( int i = 0; i < MAXIMUM_SEGMENT_CHUNKS && segmentChunks[k][i] != nullptr; i++ ) {
            delete segmentChunks[k][i];
        }
        delete[] segmentChunks[k];
    }
}

void
GalerkinLinkListTable::prepare(int element) {
    ReentrantLockGuard guard(lock);
    const int chunkIndex = element >> CHUNK_BITS;
    if ( chunkIndex >= MAXIMUM_CHUNKS ) {
        Logger::reportMessage("GalerkinLinkListTable", Logger::FATAL_ERROR, "prepare", "Too many Galerkin elements");
    }
    if ( chunks[chunkIndex] == nullptr ) {
        Chunk *newChunk = new Chunk();
        allocator->allocateUint8(newChunk->segmentClass, CHUNK_SIZE);
        allocator->allocateInt32(newChunk->segment, CHUNK_SIZE);
        allocator->allocateInt32(newChunk->size, CHUNK_SIZE);
        newChunk->segmentClassCells = ArrayListStorage::data(newChunk->segmentClass);
        newChunk->segmentCells = ArrayListStorage::data(newChunk->segment);
        newChunk->sizeCells = ArrayListStorage::data(newChunk->size);
        chunks[chunkIndex] = newChunk;
    }
    Chunk *elementChunk = chunks[chunkIndex];
    const int index = element & CHUNK_MASK;
    elementChunk->segmentClassCells[index] = static_cast<char>(NO_SEGMENT);
    elementChunk->segmentCells[index] = -1;
    elementChunk->sizeCells[index] = 0;
}

/**
A segment of the class, the last freed first; takes the lock
*/
int
GalerkinLinkListTable::allocateSegment(int segmentClass) {
    ReentrantLockGuard guard(lock);
    java::ArrayList<int> &free = freeSegments[segmentClass];
    if ( !free.isEmpty() ) {
        const int segment = free.get(free.size() - 1);
        free.remove(free.size() - 1);
        return segment;
    }
    const int segment = segmentCount[segmentClass];
    const int perChunk = segmentsPerChunk(segmentClass);
    const int chunkIndex = segment / perChunk;
    if ( chunkIndex >= MAXIMUM_SEGMENT_CHUNKS ) {
        Logger::reportMessage("GalerkinLinkListTable", Logger::FATAL_ERROR, "allocateSegment", "Too many Galerkin link list segments");
    }
    if ( segmentChunks[segmentClass][chunkIndex] == nullptr ) {
        SegmentChunk *newChunk = new SegmentChunk();
        allocator->allocateInt32(newChunk->rows, static_cast<long int>(perChunk) << segmentClass);
        newChunk->rowCells = ArrayListStorage::data(newChunk->rows);
        segmentChunks[segmentClass][chunkIndex] = newChunk;
    }
    segmentCount[segmentClass]++;
    return segment;
}

void
GalerkinLinkListTable::freeSegment(int segmentClass, int segment) {
    ReentrantLockGuard guard(lock);
    freeSegments[segmentClass].add(segment);
}

void
GalerkinLinkListTable::add(int element, int linkRow) {
    Chunk *elementChunk = chunk(element);
    const int index = element & CHUNK_MASK;
    const int size = elementChunk->sizeCells[index];
    int segmentClass = static_cast<unsigned char>(elementChunk->segmentClassCells[index]);
    if ( segmentClass == NO_SEGMENT ) {
        segmentClass = MINIMUM_CLASS;
        elementChunk->segmentCells[index] = allocateSegment(segmentClass);
        elementChunk->segmentClassCells[index] = static_cast<char>(segmentClass);
    } else if ( size == (1 << segmentClass) ) {
        if ( segmentClass == MAXIMUM_CLASS ) {
            Logger::reportMessage("GalerkinLinkListTable", Logger::FATAL_ERROR, "add", "Too many links in the list of an element");
        }
        const int oldSegment = elementChunk->segmentCells[index];
        const int *oldCells = cellsOf(segmentClass, oldSegment);
        const int newSegment = allocateSegment(segmentClass + 1);
        int *newCells = cellsOf(segmentClass + 1, newSegment);
        for ( int i = 0; i < size; i++ ) {
            newCells[i] = oldCells[i];
        }
        freeSegment(segmentClass, oldSegment);
        segmentClass++;
        elementChunk->segmentCells[index] = newSegment;
        elementChunk->segmentClassCells[index] = static_cast<char>(segmentClass);
    }
    cellsOf(segmentClass, elementChunk->segmentCells[index])[size] = linkRow;
    elementChunk->sizeCells[index] = size + 1;
}

void
GalerkinLinkListTable::truncate(int element, int size) {
    Chunk *elementChunk = chunk(element);
    const int index = element & CHUNK_MASK;
    if ( size < elementChunk->sizeCells[index] ) {
        elementChunk->sizeCells[index] = size < 0 ? 0 : size;
    }
}

void
GalerkinLinkListTable::release(int element) {
    Chunk *elementChunk = chunk(element);
    const int index = element & CHUNK_MASK;
    const int segmentClass = static_cast<unsigned char>(elementChunk->segmentClassCells[index]);
    if ( segmentClass != NO_SEGMENT ) {
        freeSegment(segmentClass, elementChunk->segmentCells[index]);
    }
    elementChunk->segmentClassCells[index] = static_cast<char>(NO_SEGMENT);
    elementChunk->segmentCells[index] = -1;
    elementChunk->sizeCells[index] = 0;
}
