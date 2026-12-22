// Must be the first import: a worker writes nothing
import "./WorkerSandbox";
import { createWorkerMessageHandler } from "@vitral/base/java/concurrent/WorkerProtocol";
import { RandomWalkFinalTracingRuntime } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkFinalTracingRuntime";
import type { RandomWalkFinalTracingRequest } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkFinalTracingWorkers";

/*
Worker module of a thread of the parallel Random Walk final tracing (see
RandomWalkFinalTracingWorkers), started by the NodeWorkerExecutor that Main
gives to RandomWalkFinalTracingWorkers: the worker half of VITRAL's worker
protocol, whose one request carries the shared scene input and the records of
the tracing. The worker runs nothing of the program: it rebuilds the scene
and the tracing state from the request, traces its rows
(RandomWalkFinalTracingRuntime) and answers; the main thread then terminates
it. If it fails, the barrier of the tracing tells the main thread (its exit
handler, see RandomWalkFinalTracingWorkers.join).

As VITRAL's NodeWorkerRuntime, but over createWorkerMessageHandler: a Node
worker receives the bare message, which the handler expects as the data of a
browser MessageEvent.
*/
const tracingPort = require("node:worker_threads").parentPort;

const handler = createWorkerMessageHandler<RandomWalkFinalTracingRequest, null>(
  (request: RandomWalkFinalTracingRequest): null => {
    RandomWalkFinalTracingRuntime.run(request);
    return null;
  },
  (response: unknown): void => {
    tracingPort.postMessage(response);
  },
);

tracingPort.on("message", (request: unknown): void => {
  handler({ data: request } as unknown as Parameters<typeof handler>[0]);
});
