#ifndef __REFINEMENT_WORKSPACE__
#define __REFINEMENT_WORKSPACE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class GalerkinElement;
class Interaction;
class RpkGeometry;
class ScratchVisibilityWorkspace;

/**
What the refinement of one interaction did to shared state, recorded by a
parallel Jacobi worker instead of being done at once, so that it can be done
later in the serial order:
- SUBDIVISION: the element was regularly subdivided (or already was); its new
  children get their ids when the event is committed
- NODES_TOO_CLOSE: the "nodes too close" warning for the receiver and source
- LINK: a refined interaction, created by the worker but not yet counted, to
  store with its receiver and transport light over
- FORK: the refinement of a sub-interaction left to another task (by its index
  in the scheduler); the events of that task go here
*/
class RefinementEvent {
  public:
    enum Kind {
        SUBDIVISION,
        NODES_TOO_CLOSE,
        LINK,
        FORK
    };

  private:
    RefinementEvent(
        Kind inKind,
        const GalerkinElement *inReceiver,
        const GalerkinElement *inSource,
        Interaction *inLink,
        long int inTask);

    Kind kind;
    const GalerkinElement *receiver;
    const GalerkinElement *source;
    Interaction *link;
    long int task;

  public:

    RefinementEvent();

    static RefinementEvent
    subdivision(GalerkinElement *element);

    static RefinementEvent
    nodesTooClose(const GalerkinElement *receiver, const GalerkinElement *source);

    static RefinementEvent
    newLink(Interaction *link);

    static RefinementEvent
    fork(long int task);

    Kind getKind() const;

    /** The subdivided element, or the receiver of the warning */
    const GalerkinElement *getReceiver() const;
    const GalerkinElement *getSource() const;
    Interaction *getLink() const;
    long int getTask() const;
};

inline
RefinementEvent::RefinementEvent() : kind(LINK), receiver(nullptr), source(nullptr), link(nullptr), task(0) {
}

inline RefinementEvent
RefinementEvent::subdivision(GalerkinElement *element) {
    return RefinementEvent(SUBDIVISION, element, nullptr, nullptr, 0);
}

inline RefinementEvent
RefinementEvent::nodesTooClose(const GalerkinElement *receiver, const GalerkinElement *source) {
    return RefinementEvent(NODES_TOO_CLOSE, receiver, source, nullptr, 0);
}

inline RefinementEvent
RefinementEvent::newLink(Interaction *link) {
    return RefinementEvent(LINK, nullptr, nullptr, link, 0);
}

inline RefinementEvent
RefinementEvent::fork(long int task) {
    return RefinementEvent(FORK, nullptr, nullptr, nullptr, task);
}

inline RefinementEvent::Kind
RefinementEvent::getKind() const {
    return kind;
}

inline const GalerkinElement *
RefinementEvent::getReceiver() const {
    return receiver;
}

inline const GalerkinElement *
RefinementEvent::getSource() const {
    return source;
}

inline Interaction *
RefinementEvent::getLink() const {
    return link;
}

inline long int
RefinementEvent::getTask() const {
    return task;
}

inline
RefinementEvent::RefinementEvent(
    Kind inKind,
    const GalerkinElement *inReceiver,
    const GalerkinElement *inSource,
    Interaction *inLink,
    long int inTask) : kind(inKind), receiver(inReceiver), source(inSource), link(inLink), task(inTask) {
}

/**
The events of the interactions refined by one worker, in the order in which
the worker refined them
*/
class RefinementRecord {
  private:
    java::ArrayList<RefinementEvent> events;
    java::ArrayList<const GalerkinElement *> nodesTooClose;

    // Not copyable: declared, not defined
    RefinementRecord(const RefinementRecord &);
    RefinementRecord &operator=(const RefinementRecord &);

  public:
    RefinementRecord();

    java::ArrayList<RefinementEvent> *getEvents();

    /** Pairs of the "nodes too close" warnings not yet turned into events */
    java::ArrayList<const GalerkinElement *> *getNodesTooClose();
};

inline
RefinementRecord::RefinementRecord() : events(), nodesTooClose() {
}

inline java::ArrayList<RefinementEvent> *
RefinementRecord::getEvents() {
    return &events;
}

inline java::ArrayList<const GalerkinElement *> *
RefinementRecord::getNodesTooClose() {
    return &nodesTooClose;
}

/**
A task of a parallel Jacobi iteration: one interaction of an element list
(refined as refineInteraction does), or a sub-interaction between two
elements forked by a subdivision (refined as refineSubInteraction does). Once
run by a worker, the result: whether a top-level interaction was refined
(replaced by the links of its events) and the range [firstEvent, endEvent) of
its events in the record of that worker
*/
class RefinementTask {
  private:
    Interaction *interaction;
    GalerkinElement *receiver;
    GalerkinElement *source;
    java::ArrayList<RpkGeometry *> *candidatesList;
    int worker;
    long int firstEvent;
    long int endEvent;
    bool refined;

    // Not copyable: declared, not defined
    RefinementTask(const RefinementTask &);
    RefinementTask &operator=(const RefinementTask &);

  public:
    explicit RefinementTask(Interaction *inInteraction);

    RefinementTask(
        GalerkinElement *inReceiver,
        GalerkinElement *inSource,
        java::ArrayList<RpkGeometry *> *inCandidatesList);

    /** nullptr for a sub-interaction */
    Interaction *getInteraction() const;
    GalerkinElement *getReceiver() const;
    GalerkinElement *getSource() const;
    java::ArrayList<RpkGeometry *> *getCandidatesList() const;
    int getWorker() const;
    long int getFirstEvent() const;
    long int getEndEvent() const;
    bool isRefined() const;

    void
    setResult(int inWorker, long int inFirstEvent, long int inEndEvent, bool inRefined);
};

inline
RefinementTask::RefinementTask(Interaction *inInteraction) : interaction(inInteraction), receiver(nullptr), source(nullptr), candidatesList(nullptr), worker(-1), firstEvent(0), endEvent(0), refined(false) {
}

inline
RefinementTask::RefinementTask(
    GalerkinElement *inReceiver,
    GalerkinElement *inSource,
    java::ArrayList<RpkGeometry *> *inCandidatesList) : interaction(nullptr), receiver(inReceiver), source(inSource), candidatesList(inCandidatesList), worker(-1), firstEvent(0), endEvent(0), refined(false) {
}

inline Interaction *
RefinementTask::getInteraction() const {
    return interaction;
}

inline GalerkinElement *
RefinementTask::getReceiver() const {
    return receiver;
}

inline GalerkinElement *
RefinementTask::getSource() const {
    return source;
}

inline java::ArrayList<RpkGeometry *> *
RefinementTask::getCandidatesList() const {
    return candidatesList;
}

inline int
RefinementTask::getWorker() const {
    return worker;
}

inline long int
RefinementTask::getFirstEvent() const {
    return firstEvent;
}

inline long int
RefinementTask::getEndEvent() const {
    return endEvent;
}

inline bool
RefinementTask::isRefined() const {
    return refined;
}

inline void
RefinementTask::setResult(int inWorker, long int inFirstEvent, long int inEndEvent, bool inRefined) {
    worker = inWorker;
    firstEvent = inFirstEvent;
    endEvent = inEndEvent;
    refined = inRefined;
}

/**
The tasks of a parallel Jacobi iteration. The items (interactions of the
element lists, fixed before the workers start) are handed out in chunks
through an atomic counter, without locking; the sub-interactions forked by
subdivisions go to a locked stack. Subdivisions fork only once the items are
all handed out, while few forked tasks wait, so that the many cheap items of
the late iterations cost no lock, and the few expensive ones of the early
iterations are shared. Workers end when no item is left, no forked task waits
and none runs (a running task may fork more). Owns its tasks.
*/
class RefinementScheduler {
  private:
    java::ArrayList<RefinementTask *> *items;
    long int numberOfItems;
    java::AtomicLong nextItem;
    long int chunk;
    java::ReentrantLock lock;
    java::Condition *condition; // Of lock, owned
    java::ArrayList<RefinementTask *> forked;
    java::ArrayList<int> pending; // Indices of forked tasks (int: ArrayList<long>::remove would be ambiguous)
    java::AtomicLong pendingCount;
    long int running;
    bool failed;
    long int forkThreshold;

    // Not copyable: declared, not defined
    RefinementScheduler(const RefinementScheduler &);
    RefinementScheduler &operator=(const RefinementScheduler &);

  public:
    /**
    @param inItems the items; owned from now on
    @param inChunk number of items handed out at once
    @param inForkThreshold sub-interactions are forked while fewer tasks wait
    */
    RefinementScheduler(java::ArrayList<RefinementTask *> *inItems, long int inChunk, long int inForkThreshold);

    ~RefinementScheduler();

    /**
    Hands out the next chunk of items, [*first, *end)
    @return false when all items were handed out
    */
    bool
    takeItems(long int *first, long int *end);

    RefinementTask *getItem(long int index) const;

    bool
    wantsMoreTasks() const;

    /**
    @return the index of the new forked task
    */
    long int
    fork(RefinementTask *task);

    /**
    Takes a forked task, waiting for one while other tasks run (call it once
    all items were handed out, and done() after running the task)
    @return the task, or nullptr when all are done (or a worker failed)
    */
    RefinementTask *
    takeForked();

    /** Called by a worker before running a chunk of items, which may fork */
    void
    startItems();

    /** The forked task or chunk of items of the calling worker is done */
    void
    done();

    /** The calling worker failed: the others stop */
    void
    fail();

    bool hasFailed() const;

    /** After the workers ended */
    const RefinementTask *getForked(long int index) const;
};

inline
RefinementScheduler::RefinementScheduler(java::ArrayList<RefinementTask *> *inItems, long int inChunk, long int inForkThreshold) : items(inItems), numberOfItems(inItems->size()), nextItem(0), chunk(inChunk), lock(), condition(lock.newCondition()), forked(), pending(), pendingCount(0), running(0), failed(false), forkThreshold(inForkThreshold) {
}

inline
RefinementScheduler::~RefinementScheduler() {
    for ( long int i = 0; i < items->size(); i++ ) {
        delete items->get(i);
    }
    delete items;
    for ( long int i = 0; i < forked.size(); i++ ) {
        delete forked.get(i);
    }
    delete condition;
}

inline bool
RefinementScheduler::takeItems(long int *first, long int *end) {
    if ( nextItem.get() >= numberOfItems ) {
        return false;
    }
    const long int start = nextItem.getAndAdd(chunk);
    if ( start >= numberOfItems ) {
        return false;
    }
    *first = start;
    *end = start + chunk < numberOfItems ? start + chunk : numberOfItems;
    return true;
}

inline RefinementTask *
RefinementScheduler::getItem(long int index) const {
    return items->get(index);
}

inline bool
RefinementScheduler::wantsMoreTasks() const {
    return nextItem.get() >= numberOfItems && pendingCount.get() < forkThreshold;
}

inline long int
RefinementScheduler::fork(RefinementTask *task) {
    lock.lock();
    const long int index = forked.size();
    forked.add(task);
    pending.add(static_cast<int>(index));
    pendingCount.incrementAndGet();
    condition->signal();
    lock.unlock();
    return index;
}

inline RefinementTask *
RefinementScheduler::takeForked() {
    lock.lock();
    while ( pending.isEmpty() && running > 0 && !failed ) {
        condition->await();
    }
    RefinementTask *task = nullptr;
    if ( !pending.isEmpty() && !failed ) {
        task = forked.get(pending.get(pending.size() - 1));
        pending.remove(pending.size() - 1);
        pendingCount.decrementAndGet();
        running++;
    } else {
        condition->signalAll();
    }
    lock.unlock();
    return task;
}

inline void
RefinementScheduler::startItems() {
    lock.lock();
    running++;
    lock.unlock();
}

inline void
RefinementScheduler::done() {
    lock.lock();
    running--;
    if ( running == 0 && pending.isEmpty() ) {
        condition->signalAll();
    }
    lock.unlock();
}

inline void
RefinementScheduler::fail() {
    lock.lock();
    running--;
    failed = true;
    nextItem.set(numberOfItems);
    condition->signalAll();
    lock.unlock();
}

inline bool
RefinementScheduler::hasFailed() const {
    return failed;
}

inline const RefinementTask *
RefinementScheduler::getForked(long int index) const {
    return forked.get(index);
}

/**
An element whose interactions are refined in a parallel Jacobi iteration: its
tasks are numberOfItems consecutive ones from firstItem, in the order of its
interaction list when the iteration starts
*/
class RefinementGroup {
  private:
    const GalerkinElement *element;
    long int firstItem;
    long int numberOfItems;

  public:
    RefinementGroup();
    RefinementGroup(const GalerkinElement *inElement, long int inFirstItem, long int inNumberOfItems);

    const GalerkinElement *getElement() const;
    long int getFirstItem() const;
    long int getNumberOfItems() const;
};

inline
RefinementGroup::RefinementGroup() : element(nullptr), firstItem(0), numberOfItems(0) {
}

inline
RefinementGroup::RefinementGroup(const GalerkinElement *inElement, long int inFirstItem, long int inNumberOfItems) : element(inElement), firstItem(inFirstItem), numberOfItems(inNumberOfItems) {
}

inline const GalerkinElement *
RefinementGroup::getElement() const {
    return element;
}

inline long int
RefinementGroup::getFirstItem() const {
    return firstItem;
}

inline long int
RefinementGroup::getNumberOfItems() const {
    return numberOfItems;
}

/**
Mutable scratch of one thread of hierarchical refinement. The serial solver
uses the scene's query workspace, the solver's form factor and scratch
visibility workspaces and no record: light transport and interaction storage
are done at once. A parallel Jacobi worker has its own query, form factor,
scratch visibility (Z-visibility clustering only) workspaces, a record
receiving what is to be done later in the serial order, the lock shared
by the workers for regular subdivision and the scheduler of their tasks.
Nothing is owned.
*/
class RefinementWorkspace {
  private:
    SceneQueryWorkspace *sceneQueryWorkspace;
    FormFactorWorkspace *formFactorWorkspace;
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;
    RefinementRecord *record;
    java::ReentrantLock *subdivisionLock;
    RefinementScheduler *scheduler;

  public:
    RefinementWorkspace(
        SceneQueryWorkspace *inSceneQueryWorkspace,
        FormFactorWorkspace *inFormFactorWorkspace,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspace,
        RefinementRecord *inRecord,
        java::ReentrantLock *inSubdivisionLock,
        RefinementScheduler *inScheduler);

    SceneQueryWorkspace *getSceneQueryWorkspace() const;
    FormFactorWorkspace *getFormFactorWorkspace() const;

    /** nullptr unless the clustering strategy is Z-visibility */
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const;

    /** nullptr for the serial solver */
    RefinementRecord *getRecord() const;

    /** nullptr for the serial solver */
    java::ReentrantLock *getSubdivisionLock() const;

    /** nullptr for the serial solver */
    RefinementScheduler *getScheduler() const;
};

inline
RefinementWorkspace::RefinementWorkspace(
    SceneQueryWorkspace *inSceneQueryWorkspace,
    FormFactorWorkspace *inFormFactorWorkspace,
    ScratchVisibilityWorkspace *inScratchVisibilityWorkspace,
    RefinementRecord *inRecord,
    java::ReentrantLock *inSubdivisionLock,
    RefinementScheduler *inScheduler) : sceneQueryWorkspace(inSceneQueryWorkspace), formFactorWorkspace(inFormFactorWorkspace), scratchVisibilityWorkspace(inScratchVisibilityWorkspace), record(inRecord), subdivisionLock(inSubdivisionLock), scheduler(inScheduler) {
}

inline SceneQueryWorkspace *
RefinementWorkspace::getSceneQueryWorkspace() const {
    return sceneQueryWorkspace;
}

inline FormFactorWorkspace *
RefinementWorkspace::getFormFactorWorkspace() const {
    return formFactorWorkspace;
}

inline ScratchVisibilityWorkspace *
RefinementWorkspace::getScratchVisibilityWorkspace() const {
    return scratchVisibilityWorkspace;
}

inline RefinementRecord *
RefinementWorkspace::getRecord() const {
    return record;
}

inline java::ReentrantLock *
RefinementWorkspace::getSubdivisionLock() const {
    return subdivisionLock;
}

inline RefinementScheduler *
RefinementWorkspace::getScheduler() const {
    return scheduler;
}

#endif
