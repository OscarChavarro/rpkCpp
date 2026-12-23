import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { NodeWorkerExecutor } from "rpk-base/dist/java/concurrent/NodeWorkerExecutor";
import { RefinementWorkers } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorkers";
import { RandomWalkFinalTracingWorkers } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkFinalTracingWorkers";
import { RpkApplication } from "./RpkApplication";
import { WorkerMemory } from "./WorkerMemory";
import { RefinementLayoutChannels } from "./RefinementLayoutChannels";

export class Main {
  public static main(args: string[] | null): void {
    const argv = new Array<string>(args === null ? 1 : args.length + 1);
    argv[0] = "rpk";
    if (args !== null) {
      for (let i = 0; i < args.length; i++) {
        argv[i + 1] = args[i]!;
      }
    }

    const application = new RpkApplication(VSDK.EPSILON);
    const result = application.entryPoint(argv, VSDK.EPSILON);
    process.exit(result);
  }
}

if ((require as any).main === module) {
  const path = require("node:path");
  // The threads of the parallel Jacobi iterations attach the main thread's
  // shared Galerkin state (see RefinementWorkerMain)
  const refinementModule = path.join(__dirname, "RefinementWorkerMain.js");
  RefinementWorkers.setWorkerFactory(
    () => new NodeWorkerExecutor(refinementModule, WorkerMemory.workerOptions()),
  );
  RefinementWorkers.setLayoutChannelFactory(RefinementLayoutChannels.nodeFactory());
  // The threads of the Random Walk final tracing rebuild the scene from the
  // shared scene input (see RandomWalkFinalTracingWorkerMain)
  const tracingModule = path.join(__dirname, "RandomWalkFinalTracingWorkerMain.js");
  RandomWalkFinalTracingWorkers.setWorkerFactory(
    () => new NodeWorkerExecutor(tracingModule, WorkerMemory.workerOptions()),
  );
  Main.main(process.argv.slice(2));
}
