#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinLinkListTable::GalerkinLinkListTable(ArrayAllocator *inAllocatorRef):
    allocatorRef(inAllocatorRef),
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
        /// OWN: new chunk; ownership passes to `chunks`; deleted in the destructor of the table.
        Chunk *newChunk = new Chunk();
        allocatorRef->allocateUint8(newChunk->segmentClass, CHUNK_SIZE);
        allocatorRef->allocateInt32(newChunk->segment, CHUNK_SIZE);
        allocatorRef->allocateInt32(newChunk->size, CHUNK_SIZE);
        newChunk->segmentClassCellsRef = ArrayListStorage<char>::data(newChunk->segmentClass);
        newChunk->segmentCellsRef = ArrayListStorage<int>::data(newChunk->segment);
        newChunk->sizeCellsRef = ArrayListStorage<int>::data(newChunk->size);
        chunks[chunkIndex] = newChunk;
    }
    /// BORROW: element of `chunks`; valid in this function; never deleted here.
    Chunk *elementChunkRef = chunks[chunkIndex];
    const int index = element & CHUNK_MASK;
    elementChunkRef->segmentClassCellsRef[index] = ((char)(NO_SEGMENT));
    elementChunkRef->segmentCellsRef[index] = -1;
    elementChunkRef->sizeCellsRef[index] = 0;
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
        /// OWN: new chunk; ownership passes to `segmentChunks`; deleted in the destructor of the
        /// table.
        SegmentChunk *newChunk = new SegmentChunk();
        allocatorRef->allocateInt32(newChunk->rows, ((long int)(perChunk)) << segmentClass);
        newChunk->rowCellsRef = ArrayListStorage<int>::data(newChunk->rows);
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
    /// BORROW: result of `GalerkinLinkListTable::chunk`; valid in this function; never deleted
    /// here.
    Chunk *elementChunkRef = chunk(element);
    const int index = element & CHUNK_MASK;
    const int size = elementChunkRef->sizeCellsRef[index];
    int segmentClass = ((unsigned char)(elementChunkRef->segmentClassCellsRef[index]));
    if ( segmentClass == NO_SEGMENT ) {
        segmentClass = MINIMUM_CLASS;
        elementChunkRef->segmentCellsRef[index] = allocateSegment(segmentClass);
        elementChunkRef->segmentClassCellsRef[index] = ((char)(segmentClass));
    } else if ( size == (1 << segmentClass) ) {
        if ( segmentClass == MAXIMUM_CLASS ) {
            Logger::reportMessage("GalerkinLinkListTable", Logger::FATAL_ERROR, "add", "Too many links in the list of an element");
        }
        const int oldSegment = elementChunkRef->segmentCellsRef[index];
        /// BORROW: result of `GalerkinLinkListTable::cellsOf`; valid in this function; never
        /// deleted here.
        const int *oldCellsRef = cellsOf(segmentClass, oldSegment);
        const int newSegment = allocateSegment(segmentClass + 1);
        /// BORROW: result of `GalerkinLinkListTable::cellsOf`; valid in this function; never
        /// deleted here.
        int *newCellsRef = cellsOf(segmentClass + 1, newSegment);
        for ( int i = 0; i < size; i++ ) {
            newCellsRef[i] = oldCellsRef[i];
        }
        freeSegment(segmentClass, oldSegment);
        segmentClass++;
        elementChunkRef->segmentCellsRef[index] = newSegment;
        elementChunkRef->segmentClassCellsRef[index] = ((char)(segmentClass));
    }
    cellsOf(segmentClass, elementChunkRef->segmentCellsRef[index])[size] = linkRow;
    elementChunkRef->sizeCellsRef[index] = size + 1;
}

void
GalerkinLinkListTable::truncate(int element, int size) {
    /// BORROW: result of `GalerkinLinkListTable::chunk`; valid in this function; never deleted
    /// here.
    Chunk *elementChunkRef = chunk(element);
    const int index = element & CHUNK_MASK;
    if ( size < elementChunkRef->sizeCellsRef[index] ) {
        elementChunkRef->sizeCellsRef[index] = size < 0 ? 0 : size;
    }
}

void
GalerkinLinkListTable::release(int element) {
    /// BORROW: result of `GalerkinLinkListTable::chunk`; valid in this function; never deleted
    /// here.
    Chunk *elementChunkRef = chunk(element);
    const int index = element & CHUNK_MASK;
    const int segmentClass = ((unsigned char)(elementChunkRef->segmentClassCellsRef[index]));
    if ( segmentClass != NO_SEGMENT ) {
        freeSegment(segmentClass, elementChunkRef->segmentCellsRef[index]);
    }
    elementChunkRef->segmentClassCellsRef[index] = ((char)(NO_SEGMENT));
    elementChunkRef->segmentCellsRef[index] = -1;
    elementChunkRef->sizeCellsRef[index] = 0;
}
