#ifndef __DISCONTINUITY_WORKER_POOL__
#define __DISCONTINUITY_WORKER_POOL__

#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

/**
The threads of the parallel phases, created once and kept until the pool is
destroyed (doc/discontinuityMeshing.md, decision 15). A thread per worker
per phase made a solve of the cube create 26 thousand threads, and every
thread start and exit flushes the TLBs of the other processors (tens of
thousands of shootdown interrupts). Here run hands a task to the workers,
worker 0 being the calling thread, and returns when every worker has
finished it. The tasks are dispatched by a generation number under one
lock, so a spurious wake-up does nothing.
*/
class WorkerPool {
  public:
    /** The work of one phase: called once per worker, from every worker at the same time */
    class Task {
      public:
        virtual ~Task();
        virtual void work(int worker) = 0;
    };

  private:
    /** The loop of one pool thread */
    class PoolThread final : public java::Runnable {
      private:
        WorkerPool *pool;
        int worker;
      public:
        PoolThread(WorkerPool *inPool, int inWorker);
        void run() final;
    };

    const int numberOfWorkers;
    java::ReentrantLock lock;
    java::Condition *workAvailable; // Owned
    java::Condition *workDone; // Owned
    java::ArrayList<PoolThread *> runnables; // Owned
    java::ArrayList<java::Thread *> threads; // Owned
    Task *currentTask; // Of the current generation, not owned
    long long generation;
    int unfinished; // Pool threads still on the current task
    bool stopping;

    // Not copyable: declared, not defined
    WorkerPool(const WorkerPool &);
    WorkerPool &operator=(const WorkerPool &);

    void serve(int worker);

  public:
    /**
    @param inNumberOfWorkers the calling thread and inNumberOfWorkers - 1 pool threads
    */
    explicit WorkerPool(int inNumberOfWorkers);

    /** Stops and joins the pool threads */
    ~WorkerPool();

    int getNumberOfWorkers() const;

    /** Runs the task on every worker and waits for all of them */
    void run(Task *task);
};

#endif
