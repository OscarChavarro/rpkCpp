#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinLinkListTable::GalerkinLinkListTable(ArrayAllocator *inAllocator):
    allocator(inAllocator),
    chunks(NULL),
    lock()
{
    chunks = new Chunk *[MAXIMUM_CHUNKS];
    for ( int i = 0; i < MAXIMUM_CHUNKS; i++ ) {
        chunks[i] = NULL;
    }
    for ( int k = 0; k < NUMBER_OF_CLASSES; k++ ) {
        segmentChunks[k] = NULL;
        segmentCount[k] = 0;
        if ( k >= MINIMUM_CLASS ) {
            segmentChunks[k] = new SegmentChunk *[MAXIMUM_SEGMENT_CHUNKS];
            for ( int c = 0; c < MAXIMUM_SEGMENT_CHUNKS; c++ ) {
                segmentChunks[k][c] = NULL;
            }
        }
    }
}

GalerkinLinkListTable::~GalerkinLinkListTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != NULL; i++ ) {
        delete chunks[i];
    }
    delete[] chunks;
    for ( int k = MINIMUM_CLASS; k <= MAXIMUM_CLASS; k++ ) {
        for ( int i = 0; i < MAXIMUM_SEGMENT_CHUNKS && segmentChunks[k][i] != NULL; i++ ) {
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
    if ( chunks[chunkIndex] == NULL ) {
        Chunk *newChunk = new Chunk();
        allocator->allocateUint8(newChunk->segmentClass, CHUNK_SIZE);
        allocator->allocateInt32(newChunk->segment, CHUNK_SIZE);
        allocator->allocateInt32(newChunk->size, CHUNK_SIZE);
        newChunk->segmentClassCells = ArrayListStorage<char>::data(newChunk->segmentClass);
        newChunk->segmentCells = ArrayListStorage<int>::data(newChunk->segment);
        newChunk->sizeCells = ArrayListStorage<int>::data(newChunk->size);
        chunks[chunkIndex] = newChunk;
    }
    Chunk *elementChunk = chunks[chunkIndex];
    const int index = element & CHUNK_MASK;
    elementChunk->segmentClassCells[index] = ((char)(NO_SEGMENT));
    elementChunk->segmentCells[index] = -1;
    elementChunk->sizeCells[index] = 0;
}

/**
A segment of the class, the last freed first; takes the lock
*/
int
GalerkinLinkListTable::allocateSegment(int segmentClass) {
    ReentrantLockGuard guard(lock);
    ArrayList<int> &free = freeSegments[segmentClass];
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
    if ( segmentChunks[segmentClass][chunkIndex] == NULL ) {
        SegmentChunk *newChunk = new SegmentChunk();
        allocator->allocateInt32(newChunk->rows, ((long int)(perChunk)) << segmentClass);
        newChunk->rowCells = ArrayListStorage<int>::data(newChunk->rows);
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
    int segmentClass = ((unsigned char)(elementChunk->segmentClassCells[index]));
    if ( segmentClass == NO_SEGMENT ) {
        segmentClass = MINIMUM_CLASS;
        elementChunk->segmentCells[index] = allocateSegment(segmentClass);
        elementChunk->segmentClassCells[index] = ((char)(segmentClass));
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
        elementChunk->segmentClassCells[index] = ((char)(segmentClass));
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
    const int segmentClass = ((unsigned char)(elementChunk->segmentClassCells[index]));
    if ( segmentClass != NO_SEGMENT ) {
        freeSegment(segmentClass, elementChunk->segmentCells[index]);
    }
    elementChunk->segmentClassCells[index] = ((char)(NO_SEGMENT));
    elementChunk->segmentCells[index] = -1;
    elementChunk->sizeCells[index] = 0;
}
