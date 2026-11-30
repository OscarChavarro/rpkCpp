import { HierarchicalRefinementStrategy } from "./HierarchicalRefinementStrategy";
import { RefinementWorkerInput, type RefinementWorkerSetup } from "./RefinementWorkerInput";
import { RefinementWorkers, type RefinementWorkerRequest } from "./RefinementWorkers";

/**
The whole run of a parallel Jacobi worker thread (see RefinementWorkers),
called by the worker module of the application: it joins the threads of the
main one and serves the refinement phase of every iteration, over the scene
and the Galerkin state it makes from the input of the first table layout
(RefinementWorkerInput), until the program ends. It imports no scene and runs
nothing else of the program (step 10 of
`doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript adaptation, without
C++ counterpart.
*/
export class RefinementWorkerRuntime {
  private constructor() {
  }

  /** Never returns: the worker ends with the program */
  public static run(request: RefinementWorkerRequest): never {
    RefinementWorkers.join(request);
    const workers = RefinementWorkers.getCurrent()!;
    const numberOfThreads = workers.getNumberOfWorkers();
    return workers.serve(
      RefinementWorkerInput.restore,
      (setup: RefinementWorkerSetup): void => {
        HierarchicalRefinementStrategy.refinementPhase(setup.scene, setup.galerkinState, workers, numberOfThreads, setup.epsilon);
      },
    );
  }
}
