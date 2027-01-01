import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { SharedBarrier } from "@vitral/base/java/concurrent/SharedBarrier";
import { SharedMemorySupport } from "@vitral/base/java/concurrent/SharedMemorySupport";
import type { WorkerExecutor, WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import type { Patch } from "../../environment/geometry/elements/Patch";
import type { RpkBackground } from "../../scene/RpkBackground";
import type { Camera } from "@vitral/base/vsdk/toolkit/environment/camera/Camera";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { CameraSnapshot } from "@vitral/base/vsdk/toolkit/environment/camera/CameraSnapshot";
import { ConstantColorBackground } from "../../scene/builder/ConstantColorBackground";
import type { Scene } from "../../scene/Scene";
import { SharedSceneInput, type SharedSceneInputData } from "../../scene/SharedSceneInput";
import type { RpkGeometry } from "../../environment/geometry/patchHierarchy/RpkGeometry";
import { StochasticRayTracingState } from "./StochasticRayTracingState";

/**
What a worker of the Random Walk final tracing receives, once, in its request:
the shared scene input (with the materials), the face indices of the light
sources in the scene's order, the camera (the values of its ray sampler) and
the background by their values,
the numeric options of the ray tracing state, the smooth shading the caller
asked for (as a C++ FinalTraceWorker receives it), and the drand48 state of
the main thread when the tracing starts
*/
export interface RandomWalkFinalTracingInputData {
  readonly [key: string]: WorkerTransferValue;
  readonly scene: SharedSceneInputData;
  readonly lights: Int32Array;
  readonly raySampler: number[];
  readonly background: number[] | null; // Colour of a ConstantColorBackground, or null for none
  readonly state: { readonly [key: string]: number };
  readonly smoothShading: boolean;
  readonly random48: number[];
}

/**
What the main thread sends to start one worker of the Random Walk final
tracing: its worker number, the shared memory of the tracing and its input
*/
export interface RandomWalkFinalTracingRequest {
  readonly [key: string]: WorkerTransferValue;
  readonly worker: number;
  readonly workers: number;
  readonly control: Int32Array;
  readonly records: Float64Array[];
  readonly input: RandomWalkFinalTracingInputData;
}

/** What a worker rebuilds from its input */
export interface RandomWalkFinalTracingSetup {
  readonly scene: Scene;
  readonly lights: ArrayList<Patch>;
  readonly raySampler: CameraRaySampler; // The main thread's, bit for bit
  readonly background: RpkBackground | null;
  readonly state: StochasticRayTracingState;
  readonly smoothShading: boolean; // The caller's, for the worker's callback data
  readonly epsilon: number; // The main thread's tolerance
}

/** Creates one worker; the application decides how (a Node worker module) */
export type RandomWalkFinalTracingFactory = () => WorkerExecutor<RandomWalkFinalTracingRequest, null>;

/**
The threads of the parallel Random Walk final tracing over shared memory
(step 11.3 of `doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript
adaptation of C++'s FinalTraceWorker threads (StochasticRaytracer::
traceRandomWalkInParallel), which share one heap.

The main thread runs the Random Walk solve once. With the parallel tracing
(BRDF sampling, no stored radiance) the tracer never reads the solution, so
the workers receive only what the tracer reads: the scene (faces, cluster
hierarchy and materials, the shared scene input of step 10), the light
sources, the camera, the background and the options of the ray tracing
state. Each worker rebuilds from them its scene objects, attaches its scene
query to the main thread's index (see SharedSceneInput), and makes its own
configuration, samplers, light list and query workspace, as a C++ worker has
its own samplers, light list and traversal workspace.

The rows are those of C++: worker i (the main thread is worker 0) traces the
rows i, i + workers, ..., and every pixel takes its stratified samples from
its own sequence (SplitMix64Sequence.startSequence((y * width + x) ^ baseSeed)). The
other random numbers come from the drand48 of the thread: C++ threads share
one, here every worker starts from the main thread's state when the tracing
starts. Each worker writes its ray count and its
pixels, in the order it traced them, to its record in shared memory; after
the barrier only the main thread touches the screen.

The workers end after their rows (the main thread terminates them).
*/
export class RandomWalkFinalTracingWorkers {
  private static readonly BARRIER_COUNT = 0;
  private static readonly BARRIER_GENERATION = 1;
  private static readonly FAILED = 2;
  private static readonly CONTROL_SIZE = 4;
  private static readonly WAIT_MILLISECONDS = 1000;

  private static workerFactory: RandomWalkFinalTracingFactory | null = null;
  private static missingFactoryReported = false;

  private readonly worker: number;
  private readonly numberOfWorkers: number;
  private readonly control: Int32Array;
  private readonly records: Float64Array[];
  private readonly barrier: SharedBarrier;
  private readonly executors: WorkerExecutor<RandomWalkFinalTracingRequest, null>[] = [];

  private constructor(worker: number, workers: number, control: Int32Array, records: Float64Array[]) {
    this.worker = worker;
    this.numberOfWorkers = workers;
    this.control = control;
    this.records = records;
    this.barrier = new SharedBarrier(control, RandomWalkFinalTracingWorkers.BARRIER_COUNT,
      RandomWalkFinalTracingWorkers.BARRIER_GENERATION, workers,
      RandomWalkFinalTracingWorkers.WAIT_MILLISECONDS, RandomWalkFinalTracingWorkers.FAILED);
  }

  /** Sets how the workers are created (normally a Node worker module) */
  public static setWorkerFactory(factory: RandomWalkFinalTracingFactory | null): void {
    RandomWalkFinalTracingWorkers.workerFactory = factory;
  }

  /** Number of rows of a worker */
  public static rowsOf(worker: number, workers: number, height: number): number {
    return worker < height ? Math.floor((height - 1 - worker) / workers) + 1 : 0;
  }

  /**
  Main thread: starts the workers of the tracing (the main thread is worker
  0). With one worker, or when no worker can be created here (no worker
  factory, no shared memory), the main thread is the only worker
  */
  public static start(
    requested: number,
    scene: Scene,
    state: StochasticRayTracingState,
    smoothShading: boolean,
    epsilon: number,
  ): RandomWalkFinalTracingWorkers {
    const camera = scene.camera as Camera;
    const width = globalThis.Math.trunc(camera.getViewportXSize());
    const height = globalThis.Math.trunc(camera.getViewportYSize());
    let workers = requested;
    if (workers > 1 && (RandomWalkFinalTracingWorkers.workerFactory === null || !SharedMemorySupport.isAvailable())) {
      if (!RandomWalkFinalTracingWorkers.missingFactoryReported) {
        RandomWalkFinalTracingWorkers.missingFactoryReported = true;
        VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "RandomWalkFinalTracingWorkers::start",
          "No final tracing workers can be created here: tracing in one thread");
      }
      workers = 1;
    }

    const records: Float64Array[] = [];
    for (let w = 0; w < workers; w++) {
      const length = 1 + 3 * RandomWalkFinalTracingWorkers.rowsOf(w, workers, height) * width;
      records.push(workers === 1 ? new Float64Array(length) : new Float64Array(SharedMemorySupport.newBuffer(8 * length)));
    }
    const control = workers === 1
      ? new Int32Array(RandomWalkFinalTracingWorkers.CONTROL_SIZE)
      : SharedMemorySupport.newWords(RandomWalkFinalTracingWorkers.CONTROL_SIZE);
    const tracing = new RandomWalkFinalTracingWorkers(0, workers, control, records);
    if (workers === 1) {
      return tracing;
    }

    const input = RandomWalkFinalTracingWorkers.capture(scene, state, smoothShading, epsilon);
    for (let w = 1; w < workers; w++) {
      const executor = RandomWalkFinalTracingWorkers.workerFactory!();
      tracing.executors.push(executor);
      executor.execute({ worker: w, workers, control, records, input }).catch((): void => {
        tracing.fail();
      });
    }
    return tracing;
  }

  /** Worker: its part of the tracing, from its request */
  public static join(request: RandomWalkFinalTracingRequest): RandomWalkFinalTracingWorkers {
    const tracing = new RandomWalkFinalTracingWorkers(request.worker, request.workers, request.control, request.records);
    // A worker that ends badly (i.e. a fatal error) must not leave the others
    // waiting for it
    process.on("exit", (code: number): void => {
      if (code !== 0) {
        tracing.fail();
      }
    });
    return tracing;
  }

  public getWorker(): number {
    return this.worker;
  }

  public getNumberOfWorkers(): number {
    return this.numberOfWorkers;
  }

  /** The record of a worker: its ray count, then the r, g, b of its pixels in the order it traced them */
  public getRecord(worker: number): Float64Array {
    return this.records[worker]!;
  }

  /** A worker failed: the others stop */
  public fail(): void {
    Atomics.store(this.control, RandomWalkFinalTracingWorkers.FAILED, 1);
    this.barrier.wakeAll();
  }

  /**
  End of this thread's rows: waits for all the workers. In the main thread,
  the workers are then terminated
  */
  public finish(): void {
    if (this.numberOfWorkers > 1 && !this.barrier.arrive(null)) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RandomWalkFinalTracingWorkers::finish", "A final tracing worker failed");
    }
    for (const executor of this.executors) {
      executor.terminate();
    }
    this.executors.length = 0;
  }

  private static capture(
    scene: Scene,
    state: StochasticRayTracingState,
    smoothShading: boolean,
    epsilon: number,
  ): RandomWalkFinalTracingInputData {
    const allocator = new SharedArrayAllocator(new SharedRegion());
    const nodeNumbers = new Map<RpkGeometry, number>();
    const sharedScene = SharedSceneInput.capture(scene, allocator, nodeNumbers, epsilon);

    const sources = scene.lightSourcePatchList;
    const numberOfLights = sources === null ? 0 : sources.length;
    const lights = allocator.allocateInt32(numberOfLights);
    for (let i = 0; i < numberOfLights; i++) {
      const light = sources![i]!;
      const face = light.getFaceIndex();
      if (face < 0 || face >= scene.getNumberOfFaces() || scene.getFace(face) !== light) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RandomWalkFinalTracingWorkers::capture",
          "A light source is not a face of the scene");
      }
      lights[i] = face;
    }

    let background: number[] | null = null;
    if (scene.background !== null) {
      if (!(scene.background instanceof ConstantColorBackground) || scene.background.bkgPatch !== null) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RandomWalkFinalTracingWorkers::capture",
          "Only a constant colour background can be given to the final tracing workers");
      }
      const color = (scene.background as ConstantColorBackground).getColor();
      background = [color.getRed(), color.getGreen(), color.getBlue()];
    }

    const options: { [key: string]: number } = {};
    for (const [key, value] of Object.entries(state)) {
      if (typeof value === "number") {
        options[key] = value;
      }
    }

    // The main thread's drand48 state, which seed48 gives back when it is set
    const random48 = Rand48.seed48([0, 0, 0]);
    Rand48.seed48(random48);

    return {
      scene: sharedScene,
      lights,
      raySampler: RandomWalkFinalTracingWorkers.describeRaySampler(scene.camera as Camera),
      background,
      state: options,
      smoothShading,
      random48,
    };
  }

  /** Worker: the scene and tracing state of its input */
  public static restore(input: RandomWalkFinalTracingInputData): RandomWalkFinalTracingSetup {
    const scene = SharedSceneInput.restore(input.scene, []);
    const lights = new ArrayList<Patch>();
    const lightList: Patch[] = [];
    for (let i = 0; i < input.lights.length; i++) {
      const light = scene.getFace(input.lights[i]!);
      lights.add(light);
      lightList.push(light);
    }
    scene.lightSourcePatchList = lightList;

    const raySampler = RandomWalkFinalTracingWorkers.restoreRaySampler(input.raySampler);
    // The tracing reads the camera only through the ray sampler
    scene.camera = null;
    const background = input.background === null ? null
      : new ConstantColorBackground(new ColorRgbMutable(input.background[0]!, input.background[1]!, input.background[2]!));
    scene.background = background;

    const state = new StochasticRayTracingState();
    const fields = state as unknown as { [key: string]: unknown };
    for (const [key, value] of Object.entries(input.state)) {
      if (typeof fields[key] === "number") {
        fields[key] = value;
      }
    }

    Rand48.seed48(input.random48);
    return { scene, lights, raySampler, background, state, smoothShading: input.smoothShading, epsilon: input.scene.epsilon };
  }

  private static pushVector(vector: Vector3Dd, values: number[]): void {
    values.push(vector.x(), vector.y(), vector.z());
  }

  /**
  The values of the camera that its ray sampler copies (CameraRaySampler's
  constructor): eye position, front, left, up, the scaled frame of its last
  updateVectors (front, up, right), projection mode, orthogonal zoom and
  viewport size
  */
  private static describeRaySampler(camera: Camera): number[] {
    const values: number[] = [];
    RandomWalkFinalTracingWorkers.pushVector(camera.getPosition(), values);
    RandomWalkFinalTracingWorkers.pushVector(camera.getFront(), values);
    RandomWalkFinalTracingWorkers.pushVector(camera.getLeft(), values);
    RandomWalkFinalTracingWorkers.pushVector(camera.getUp(), values);
    RandomWalkFinalTracingWorkers.pushVector(camera.getFrontWithScale(), values);
    RandomWalkFinalTracingWorkers.pushVector(camera.getUpWithScale(), values);
    RandomWalkFinalTracingWorkers.pushVector(camera.getRightWithScale(), values);
    values.push(camera.getProjectionMode(), camera.getOrthogonalZoom(), camera.getViewportXSize(), camera.getViewportYSize());
    return values;
  }

  /**
  The ray sampler of the main thread's camera, bit for bit: built from a
  camera snapshot that holds the very values the sampler copies
  */
  private static restoreRaySampler(values: number[]): CameraRaySampler {
    let next = 0;
    const value = (): number => values[next++]!;
    const vector = (): Vector3Dd => {
      const x = value();
      const y = value();
      const z = value();
      return new Vector3Dd(x, y, z);
    };
    const eyePosition = vector();
    const front = vector();
    const left = vector();
    const up = vector();
    const frontWithScale = vector();
    const upWithScale = vector();
    const rightWithScale = vector();
    const projectionMode = value();
    const orthogonalZoom = value();
    const viewportXSize = value();
    const viewportYSize = value();
    return new CameraRaySampler(new CameraSnapshot(eyePosition, front, left, up, projectionMode, orthogonalZoom,
      viewportXSize, viewportYSize, frontWithScale, upWithScale, rightWithScale));
  }
}
