import type {
  RefinementLayoutChannel,
  RefinementLayoutChannelFactory,
} from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorkers";

/*
The layout channels of the parallel Jacobi iterations over Node (see
RefinementWorkers.setLayoutChannelFactory): a Node BroadcastChannel, received
synchronously with receiveMessageOnPort, as a worker waits in Atomics.wait
and runs no event loop. The names VITRAL gives are unique in the program;
the process id makes them unique among the programs of the machine. Main
and RefinementWorkerMain set the same factory.
*/
export class RefinementLayoutChannels {
  private constructor() {
  }

  public static nodeFactory(): RefinementLayoutChannelFactory {
    const workerThreads = require("node:worker_threads");
    return (name: string): RefinementLayoutChannel => {
      const channel = new workerThreads.BroadcastChannel("rpk-" + String(process.pid) + "-" + name);
      return {
        postMessage(message: unknown): void {
          channel.postMessage(message);
        },
        receive(): unknown {
          const received = workerThreads.receiveMessageOnPort(channel);
          return received === undefined ? undefined : received.message;
        },
        close(): void {
          channel.close();
        },
      };
    };
  }
}
