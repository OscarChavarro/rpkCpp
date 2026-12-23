#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerPool.h"

WorkerPool::Task::~Task() {
}

WorkerPool::WorkerPool(int inNumberOfWorkers):
    numberOfWorkers(inNumberOfWorkers < 1 ? 1 : inNumberOfWorkers)
{
}

WorkerPool::~WorkerPool() {
}

int
WorkerPool::getNumberOfWorkers() const {
    return numberOfWorkers;
}

void
WorkerPool::run(Task *task) {
    int worker;
    for ( worker = 0; worker < numberOfWorkers; worker++ ) {
        task->work(worker);
    }
}
