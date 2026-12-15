#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/WorkerPool.h"

WorkerPool::Task::~Task() {
}

WorkerPool::PoolThread::PoolThread(WorkerPool *inPool, int inWorker):
    java::Runnable(),
    pool(inPool),
    worker(inWorker)
{
}

void
WorkerPool::PoolThread::run() {
    pool->serve(worker);
}

WorkerPool::WorkerPool(int inNumberOfWorkers):
    numberOfWorkers(inNumberOfWorkers < 1 ? 1 : inNumberOfWorkers),
    lock(),
    workAvailable(nullptr),
    workDone(nullptr),
    runnables(),
    threads(),
    currentTask(nullptr),
    generation(0),
    unfinished(0),
    stopping(false)
{
    workAvailable = lock.newCondition();
    workDone = lock.newCondition();
    for ( int w = 1; w < numberOfWorkers; w++ ) {
        runnables.add(new PoolThread(this, w));
        threads.add(new java::Thread(runnables.get(w - 1)));
    }
    for ( long t = 0; t < threads.size(); t++ ) {
        threads.get(t)->start();
    }
}

WorkerPool::~WorkerPool() {
    lock.lock();
    stopping = true;
    workAvailable->signalAll();
    lock.unlock();
    for ( long t = 0; t < threads.size(); t++ ) {
        threads.get(t)->join();
        delete threads.get(t);
        delete runnables.get(t);
    }
    delete workAvailable;
    delete workDone;
}

int
WorkerPool::getNumberOfWorkers() const {
    return numberOfWorkers;
}

/**
The loop of pool thread worker: waits for a generation it has not served,
runs its task, reports the end
*/
void
WorkerPool::serve(int worker) {
    long long served = 0;
    while ( true ) {
        lock.lock();
        while ( !stopping && generation == served ) {
            workAvailable->await();
        }
        if ( stopping ) {
            lock.unlock();
            return;
        }
        served = generation;
        Task *task = currentTask;
        lock.unlock();

        task->work(worker);

        lock.lock();
        unfinished--;
        if ( unfinished == 0 ) {
            workDone->signal();
        }
        lock.unlock();
    }
}

void
WorkerPool::run(Task *task) {
    if ( numberOfWorkers == 1 ) {
        task->work(0);
        return;
    }
    lock.lock();
    currentTask = task;
    unfinished = numberOfWorkers - 1;
    generation++;
    workAvailable->signalAll();
    lock.unlock();

    task->work(0);

    lock.lock();
    while ( unfinished > 0 ) {
        workDone->await();
    }
    currentTask = nullptr;
    lock.unlock();
}
