#ifndef __DISCONTINUITY_WORKER_POOL__
#define __DISCONTINUITY_WORKER_POOL__

/**
The workers of the parallel phases (doc/discontinuityMeshing.md, decision
15). The cpp port keeps threads for the workers, created once and kept
until the pool is destroyed, worker 0 being the calling thread. This port
has no threads (there are none under DOS): run hands the task to every
worker in turn, in the calling thread, in worker order. Each worker only
writes its own results, so the solution is the one of the cpp port at any
number of threads.
*/
class WorkerPool {
  public:
    /** The work of one phase: called once per worker */
    class Task {
      public:
        virtual ~Task();
        virtual void work(int worker) = 0;
    };

  private:
    const int numberOfWorkers;

    // Not copyable: declared, not defined
    WorkerPool(const WorkerPool &);
    WorkerPool &operator=(const WorkerPool &);

  public:
    /**
    @param inNumberOfWorkers the workers, run one after the other in the
    calling thread
    */
    explicit WorkerPool(int inNumberOfWorkers);

    ~WorkerPool();

    int getNumberOfWorkers() const;

    /** Runs the task on every worker, in worker order */
    /// BORROW: `taskRef`: valid during the call; never deleted here.
    void run(Task *taskRef);
};

#endif
