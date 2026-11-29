import type { NodeWorkerOptions } from "rpk-base/dist/java/concurrent/NodeWorkerExecutor";

/*
Memory settings of the worker threads (the parallel Jacobi workers, see
RefinementWorkers, and the Random Walk final tracing workers, see
RandomWalkFinalTracingWorkers).

Every worker has its own V8 heap, with its rebuilt scene objects and its
scratch, so its garbage counts as many times as there are threads. Left to
its own heuristics, with the 16 GB old space limit of runNodeProgram.mjs, V8
lets each heap grow far beyond its live data before a full collection, and
gives every worker the young generation of a large heap. Two settings keep
the heaps close to their live data:
- a full garbage collection by every parallel Jacobi worker after each
  refinement phase (RefinementWorkers.setMemoryReclaimer), through V8's gc
  function, enabled here at run time as --expose-gc does;
- a small young generation for the workers (their resourceLimits), so their
  scavenges stay cheap and short lived garbage does not take memory.
The old space of the workers keeps the limit of the main thread.
*/
export class WorkerMemory {
  /** Young generation of each worker, in MB */
  private static readonly WORKER_YOUNG_GENERATION_MB = 16;

  private static collector: (() => void) | null | undefined = undefined;

  /** V8's full garbage collection, or null when the engine does not give it */
  public static fullCollection(): (() => void) | null {
    if (WorkerMemory.collector === undefined) {
      WorkerMemory.collector = null;
      try {
        require("node:v8").setFlagsFromString("--expose-gc");
        const gc: unknown = require("node:vm").runInNewContext("gc");
        if (typeof gc === "function") {
          WorkerMemory.collector = gc as () => void;
        }
      }
      catch {
        WorkerMemory.collector = null;
      }
    }
    return WorkerMemory.collector;
  }

  /** The options of the Node worker of a worker thread */
  public static workerOptions(): NodeWorkerOptions {
    return { resourceLimits: { maxYoungGenerationSizeMb: WorkerMemory.WORKER_YOUNG_GENERATION_MB } };
  }
}
