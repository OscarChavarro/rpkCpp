// Must be the first import: a worker writes nothing
import "./WorkerSandbox";
import { createWorkerMessageHandler } from "@vitral/base/java/concurrent/WorkerProtocol";
import { RefinementWorkerRuntime } from "rpk-base/dist/vsdk/toolkit/galerkin/refinement/RefinementWorkerRuntime";
import {
  RefinementWorkers,
  type RefinementWorkerRequest,
} from "rpk-base/dist/vsdk/toolkit/galerkin/refinement/RefinementWorkers";
import { WorkerMemory } from "./WorkerMemory";

/*
Worker module of a thread of the parallel Jacobi iterations over the shared
Galerkin state (see RefinementWorkers), started by the NodeWorkerExecutor that
Main gives to RefinementWorkers: the worker half of VITRAL's worker protocol,
whose one request carries the shared memory of the iterations. The worker
runs nothing of the program: it imports no scene, and serves the refinement
phase of every iteration over the scene and state it rebuilds from the shared
input of the first table layout (RefinementWorkerRuntime); it ends with the
program and never answers the request. The sandbox stays, so that a worker
writes nothing (i.e. the warnings of the scene objects it rebuilds).

As VITRAL's NodeWorkerRuntime, but over createWorkerMessageHandler: a Node
worker receives the bare message, which the handler expects as the data of a
browser MessageEvent.
*/
const workerPort = require("node:worker_threads").parentPort;

const handler = createWorkerMessageHandler<RefinementWorkerRequest, null>(
  (request: RefinementWorkerRequest): null => {
    try {
      RefinementWorkers.setMemoryReclaimer(WorkerMemory.fullCollection());
      RefinementWorkerRuntime.run(request);
    }
    catch (error: unknown) {
      RefinementWorkers.failWorker();
      throw error;
    }
    return null;
  },
  (response: unknown): void => {
    workerPort.postMessage(response);
  },
);

workerPort.on("message", (request: unknown): void => {
  handler({ data: request } as unknown as Parameters<typeof handler>[0]);
});
