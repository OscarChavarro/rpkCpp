#ifndef __GALERKIN_LINK_LIST_TABLE__
#define __GALERKIN_LINK_LIST_TABLE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"

/**
The lists of links of the elements of a Galerkin solve as a table (step 11.1e
of `doc/typeScriptSharedMemoryAllocationPlan.md`): the list of an element
number is a sequence of link rows (see GalerkinLinkTable) with index based
operations, in the order the links were added, as the growable list per
element it replaces.

Per element number (chunks of `1 << CHUNK_BITS` rows that never move, as the
GalerkinElementTable) the columns are `segmentClass` (uint8, NO_SEGMENT when
the list has no storage), `segment` and `size` (int32). The rows of a list
live in one segment: a segment of class `k` holds `1 << k` link rows, from
MINIMUM_CLASS to MAXIMUM_CLASS. The segments of class `k` live in chunks of
`max(1, SEGMENT_CHUNK_CELLS >> k)` segments, through a directory of
MAXIMUM_SEGMENT_CHUNKS chunk pointers per class allocated upfront, so that
reading never meets a directory being replaced. When a list is full, `add`
moves it to a segment of the next class (the rows are copied and the old
segment is freed). Free segments of a class are reused last released first.
All the cells are allocated through an ArrayAllocator, so that the TypeScript
port can place them in shared memory.

Locking: `prepare` (the per-element chunks), and the allocation and freeing
of segments, take the lock of the table; reads and writes of the cells take
none. This relies on the invariant that two threads never change the list of
the same element at the same time, and that no thread reads a list while
another one changes it. In HierarchicalRefinementStrategy it holds as
follows (checked 2026-11-29):
- Serial refinement, linking (LinkingSimpleStrategy,
  LinkingClusteredStrategy, the lazy linking of the gathering and shooting
  strategies) and destruction run on one thread.
- Parallel Jacobi, phase 1 (refinement workers): the item lists are
  collected before the workers start (collectRefinementItems); a worker
  never adds, sets or truncates a list. hierarchicRefinementStoreInteraction
  returns after recording a RefinementEvent::newLink when the workspace has
  a record, and interactionDestroy of refined links is left to the commit.
  The only element changes of the workers, regular subdivisions under the
  subdivisionLock, create elements whose lists are prepared empty (`prepare`,
  under the lock of this table) and that no other thread reads until the
  workers have joined.
- Parallel Jacobi, phase 2 (commit: commitRefinementTask, which adds the
  links of the records to their receivers, and the compaction of each
  group's list with setInteraction / truncateInteractions) runs on the
  calling thread after the workers have joined; the parallel light transport
  that follows (applyLightTransports) does not touch the lists.

Turbo C++ port note: this port has no threads (no parallel Jacobi), so the
invariant above holds trivially; on DOS VITRAL's `ReentrantLock` is single
threaded (no-op mutexes) and only kept to follow the cpp port. Under Turbo
C++ 3.0 (large model, 16 bit `int`, at most 64 KB per allocation):
- element chunks of 256 rows and 127 element chunks, the sizes of the
  GalerkinElementTable of this port, so that every element number fits in an
  `int`
- SEGMENT_CHUNK_CELLS `1 << 14` (32 KB of 2 byte `int`), so that each
  segment chunk stays below 64 KB (`1 << 15` cells would be 64 KB)
- MAXIMUM_CLASS 14: `1 << 14` is the largest power of two that a 16 bit
  `int` indexes (`1 << 15` overflows it); a longer list is fatal
- MAXIMUM_SEGMENT_CHUNKS 7, so that the segment numbers of the smallest
  class (4096 segments per chunk) fit in an `int` (28672 < 32768); 7 chunks
  of 32 KB per class is more than conventional memory leaves for the lists
*/
class GalerkinLinkListTable {
  private:
#ifdef __TURBOC__
    static const int MAXIMUM_CLASS = 14;
#else
    static const int MAXIMUM_CLASS = 30;
#endif
    class Chunk {
  public:
        ArrayList<char> segmentClass;
        ArrayList<int> segment;
        ArrayList<int> size;
        // The cells of the columns (data() of the lists, which never grow)
        /// BORROW: cells of the column list `segmentClass` of this chunk, which owns them; never
        /// deleted here.
        char *segmentClassCellsRef;
        /// BORROW: cells of the column list `segment` of this chunk, which owns them; never deleted
        /// here.
        int *segmentCellsRef;
        /// BORROW: cells of the column list `size` of this chunk, which owns them; never deleted
        /// here.
        int *sizeCellsRef;
};

    class SegmentChunk {
  public:
        ArrayList<int> rows;
        /// BORROW: cells of the column list `rows` of this chunk, which owns them; never deleted
        /// here.
        int *rowCellsRef;
};

    static const int NUMBER_OF_CLASSES = MAXIMUM_CLASS + 1;

    /// BORROW (return): element of `chunks`; never deleted by the caller.
    Chunk *chunk(int element) const;

    static int segmentsPerChunk(int segmentClass);

    /// BORROW (return): attribute `rowCellsRef`; never deleted by the caller.
    int *cellsOf(int segmentClass, int segment) const;

    /// BORROW (return): result of `GalerkinLinkListTable::cellsOf`; never deleted by the caller.
    int *segmentCells(int element) const;

    int allocateSegment(int segmentClass);
    void freeSegment(int segmentClass, int segment);

    /// BORROW: shared allocator (`HeapArrayAllocator::getInstance`); outlives this table; never
    /// deleted here.
    ArrayAllocator *allocatorRef;
    /// OWN: deleted in `GalerkinLinkListTable::~GalerkinLinkListTable`.
    Chunk **chunks;
    /// OWN: directories and their chunks; deleted in the destructor.
    SegmentChunk **segmentChunks[NUMBER_OF_CLASSES]; // Directories, MAXIMUM_SEGMENT_CHUNKS entries
    int segmentCount[NUMBER_OF_CLASSES]; // Segments given per class
    ArrayList<int> freeSegments[NUMBER_OF_CLASSES];
    ReentrantLock lock;

    // Not copyable: declared, not defined
    GalerkinLinkListTable(const GalerkinLinkListTable &);
    GalerkinLinkListTable &operator=(const GalerkinLinkListTable &);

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
    static const int NO_SEGMENT = 255;
    static const int MINIMUM_CLASS = 2;
#ifdef __TURBOC__
    static const int SEGMENT_CHUNK_CELLS = 1 << 14;
    static const int MAXIMUM_SEGMENT_CHUNKS = 7;
#else
    static const int SEGMENT_CHUNK_CELLS = 1 << 16;
    static const int MAXIMUM_SEGMENT_CHUNKS = 1 << 14;
#endif

    /// BORROW: `inAllocatorRef`: kept in attribute `allocatorRef` (see its owner); never deleted
    /// here.
    explicit GalerkinLinkListTable(ArrayAllocator *inAllocatorRef);
    ~GalerkinLinkListTable();

    /**
    Makes the list of a reserved element row empty, without segment; called
    when the element is created
    */
    void prepare(int element);

    /** @return the number of links of the list of the element */
    int getSize(int element) const;

    /** @return the link row at the index of the list of the element */
    int get(int element, int index) const;

    /** Replaces the link row at the index of the list of the element */
    void set(int element, int index, int linkRow);

    /** Appends the link row to the list of the element */
    void add(int element, int linkRow);

    /** Removes the links from the index size on, keeping the segment */
    void truncate(int element, int size);

    /** Empties the list of the element and frees its segment */
    void release(int element);
};

inline int
GalerkinLinkListTable::getSize(int element) const {
    return chunk(element)->sizeCellsRef[element & CHUNK_MASK];
}

inline int
GalerkinLinkListTable::get(int element, int index) const {
    return segmentCells(element)[index];
}

inline void
GalerkinLinkListTable::set(int element, int index, int linkRow) {
    segmentCells(element)[index] = linkRow;
}

inline GalerkinLinkListTable::Chunk *
GalerkinLinkListTable::chunk(int element) const {
    return chunks[element >> CHUNK_BITS];
}

inline int
GalerkinLinkListTable::segmentsPerChunk(int segmentClass) {
    const int segments = SEGMENT_CHUNK_CELLS >> segmentClass;
    return segments < 1 ? 1 : segments;
}

inline int *
GalerkinLinkListTable::cellsOf(int segmentClass, int segment) const {
    const int perChunk = segmentsPerChunk(segmentClass);
    return segmentChunks[segmentClass][segment / perChunk]->rowCellsRef
        + (((long int)(segment % perChunk)) << segmentClass);
}

inline int *
GalerkinLinkListTable::segmentCells(int element) const {
    /// BORROW: result of `GalerkinLinkListTable::chunk`; valid in this function; never deleted
    /// here.
    const Chunk *elementChunkRef = chunk(element);
    const int index = element & CHUNK_MASK;
    return cellsOf(((unsigned char)(elementChunkRef->segmentClassCellsRef[index])), elementChunkRef->segmentCellsRef[index]);
}

#endif
