import { Statistics } from "../../common/statistics/Statistics";
import { RendererConfiguration } from "../../material/RendererConfiguration";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { RandomWalkFinalTracingWorkers, type RandomWalkFinalTracingRequest } from "./RandomWalkFinalTracingWorkers";
import { StochasticRaytracer } from "./StochasticRaytracer";
import { StochasticRaytracerCallbackData } from "./StochasticRaytracerCallbackData";
import { StochasticRaytracingConfiguration } from "./StochasticRaytracingConfiguration";

/**
What a worker of the parallel Random Walk final tracing runs (see
RandomWalkFinalTracingWorkers), called by its worker module: rebuilds the
scene and the tracing state from its input, makes its own configuration
(samplers, light list; no screen and no radiance method, as the tracing
reads no stored radiance; the tone mapping context only completes the
configuration, which does not use it without a screen), traces its rows into
its shared record and waits for the other workers (or, if it fails, makes
them stop).
*/
export class RandomWalkFinalTracingRuntime {
  public static run(request: RandomWalkFinalTracingRequest): void {
    const tracing = RandomWalkFinalTracingWorkers.join(request);
    try {
      const setup = RandomWalkFinalTracingWorkers.restore(request.input);
      const config = new StochasticRaytracingConfiguration(
        setup.camera, setup.state, setup.lights, null, new ToneMappingContext(setup.epsilon), null, false);
      const callbackData = new StochasticRaytracerCallbackData(config, null, new RendererConfiguration());
      Statistics.instance().rayTracer.resetCounters();
      StochasticRaytracer.traceRows(setup.scene, config, callbackData, tracing.getWorker(),
        tracing.getNumberOfWorkers(), tracing.getRecord(tracing.getWorker()));
      config.release();
    }
    catch (error: unknown) {
      // The main thread waits for this worker at the barrier
      tracing.fail();
      throw error;
    }
    tracing.finish();
  }
}
