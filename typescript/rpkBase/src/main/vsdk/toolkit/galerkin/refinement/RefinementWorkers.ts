import { SharedBarrier } from "@vitral/base/java/concurrent/SharedBarrier";
import { SharedCondition } from "@vitral/base/java/concurrent/SharedCondition";
import { SharedCounter } from "@vitral/base/java/concurrent/SharedCounter";
import { SharedLock } from "@vitral/base/java/concurrent/SharedLock";
import { SharedMemorySupport } from "@vitral/base/java/concurrent/SharedMemorySupport";
import type { WorkerExecutor, WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import type { RenderRayStatistics } from "@vitral/base/vsdk/toolkit/common/statistics/RenderRayStatistics";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinElementTable, type GalerkinElementTableColumns } from "../hierarchicalModel/GalerkinElementTable";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinLinkListTable, GalerkinLinkListTableChunk } from "../hierarchicalModel/GalerkinLinkListTable";
import { GalerkinLinkTable, type GalerkinLinkTableColumns } from "../hierarchicalModel/GalerkinLinkTable";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState";
import type { RefinementWorkerInputData, RefinementWorkerSetup } from "./RefinementWorkerInput";

const workerThreads = require("node:worker_threads");

/**
What the main thread sends to start one parallel Jacobi worker (see
RefinementWorkers): its worker number, the shared memory of the iterations,
and the name of the channel of the table layouts
*/
export interface RefinementWorkerRequest {
  readonly worker: number;
  readonly threads: number;
  readonly channel: string;
  readonly control: Int32Array;
  readonly values: Float64Array;
  readonly records: Float64Array[];
  readonly itemRows: Int32Array;
  readonly itemResults: Int32Array;
  readonly forkTable: Int32Array;
  readonly forkData: Float64Array;
  readonly pendingTasks: Int32Array;
  readonly [key: string]: WorkerTransferValue;
}

/**
Makes a worker's scene and Galerkin state from the input of the first layout,
over the attached tables
*/
export type RefinementWorkerInitializer = (
  input: RefinementWorkerInputData,
  elements: GalerkinElementTable,
  links: GalerkinLinkTable,
  lists: GalerkinLinkListTable,
) => RefinementWorkerSetup;

/** Creates one worker; the application decides how (a Node worker module) */
export type RefinementWorkerFactory = () => WorkerExecutor<RefinementWorkerRequest, null>;

/**
What the main thread publishes, at the start of an iteration, of its shared
tables: the chunks the workers did not attach yet (views of the
SharedArrayBuffers of the SharedRegion, which the structured clone of the
message shares) and the number of element rows; the first one also carries
the input of the workers (the shared scene input, the options, the bindings
of the elements of the initialization)
*/
interface RefinementLayout {
  readonly sequence: number;
  readonly input: RefinementWorkerInputData | null;
  readonly coefficientsPerElement: number;
  readonly coefficientsPerLink: number;
  readonly numberOfElements: number;
  readonly elementChunks: Array<{ readonly index: number; readonly columns: GalerkinElementTableColumns }>;
  readonly linkChunks: Array<{ readonly index: number; readonly columns: GalerkinLinkTableColumns }>;
  readonly listChunks: Array<{ readonly index: number; readonly columns: GalerkinLinkListTableChunk }>;
  readonly segmentChunks: Array<{ readonly segmentClass: number; readonly index: number; readonly rows: Int32Array }>;
}

/**
The threads of the parallel Jacobi iterations over the shared Galerkin state
(step 11.2 of `doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript
adaptation, without C++ counterpart (C++ threads share one heap).

The main thread owns the scene and the Galerkin state: its element, link and
link list tables live in a SharedRegion (prepareAllocator, from the first
element on). The workers are started at the first parallel Jacobi iteration
and run nothing of the program (step 10): with the first table layout they
receive the shared scene input and the options of the state
(RefinementWorkerInput), rebuild from them the scene objects the refinement
reads (attaching the main thread's scene index, see SharedSceneInput),
attach the main thread's tables and make handles for the elements of the
initialization (serve). From then on they take part in the refinement
phase of every iteration, and in nothing else.

An iteration (refineInteractionsInParallel):
1. The main thread collects the items (the links of the element lists, in
   the serial order) into the shared item rows, the refinement thresholds
   into the shared values, and publishes the table chunks that are new since
   the last iteration on the layout channel; the workers attach them.
2. Every thread (the main one is worker 0) takes items from the SharedCounter
   of the control words, refines them reading the frozen shared state, and
   writes only its own RefinementRecord. Sub-elements are made in a scratch
   table of the thread (GalerkinElement.UNCOMMITTED), work links in a scratch
   link table: nothing shared is written.
3. After the barrier, only the main thread commits the records in the serial
   order: subdivisions (reserve(4)), new links, destruction and compaction of
   the refined links, then light transport. So the element numbers and ids,
   the lists and every floating point sum are those of the serial run.
4. The workers forget their scratch, and the handles they made on demand
   (GalerkinElementTable.forgetTransientHandles), and wait for the next
   iteration.

The table layout goes through a Node BroadcastChannel (received synchronously
with receiveMessageOnPort, as a worker waits in Atomics.wait and runs no event
loop); the other shared memory is given once, in the request.
*/
export class RefinementWorkers {
  // Words of the control array
  public static readonly LOCK = 0;
  public static readonly CONDITION = 1;
  public static readonly NEXT_ITEM = 2;
  public static readonly PENDING_COUNT = 3;
  public static readonly RUNNING = 4;
  public static readonly FAILED = 5;
  public static readonly FORK_COUNT = 6;
  public static readonly FORK_DATA_SIZE = 7;
  private static readonly BARRIER_COUNT = 8;
  private static readonly BARRIER_GENERATION = 9;
  private static readonly NUMBER_OF_ITEMS = 10;
  private static readonly PARENT_ELEMENT = 11;
  private static readonly LAYOUT_SEQUENCE = 12;
  private static readonly HEADER_SIZE = 16;
  // Words of each worker, after the header
  private static readonly RECORD_SIZE = 0;
  private static readonly WORDS_PER_WORKER = 1;
  // Values
  private static readonly MINIMUM_AREA = 0;
  private static readonly RADIANCE_ERROR_THRESHOLD = 1;
  private static readonly POWER_ERROR_THRESHOLD_NUMERATOR = 2;
  private static readonly MAX_DIRECT_POTENTIAL = 3;
  private static readonly ITERATION_NUMBER = 4;
  private static readonly MAX_DIRECT_IMPORTANCE = 5;
  private static readonly VALUES_HEADER_SIZE = 8;

  private static readonly RECORD_MAXIMUM_BYTES = 2 ** 33;
  private static readonly ITEM_ROWS_MAXIMUM_BYTES = 2 ** 32;
  private static readonly ITEM_RESULTS_MAXIMUM_BYTES = 2 ** 34;
  private static readonly FORK_TABLE_MAXIMUM_BYTES = 2 ** 31;
  private static readonly FORK_DATA_MAXIMUM_BYTES = 2 ** 32;
  private static readonly PENDING_TASKS_MAXIMUM_BYTES = 2 ** 30;
  private static readonly WAIT_MILLISECONDS = 1000;

  private static workerFactory: RefinementWorkerFactory | null = null;
  private static current: RefinementWorkers | null = null;
  private static joined = false;
  private static missingFactoryReported = false;
  private static memoryReclaimer: (() => void) | null = null;
  private static channelCount = 0;

  private readonly numberOfThreads: number;
  private readonly worker: number;
  private readonly control: Int32Array;
  private readonly values: Float64Array;
  private readonly records: Float64Array[];
  private readonly itemRows: Int32Array;
  private readonly itemResults: Int32Array;
  private readonly forkTable: Int32Array;
  private readonly forkData: Float64Array;
  private readonly pendingTasks: Int32Array;
  private readonly nextItem: SharedCounter;
  private readonly mutex: SharedLock;
  private readonly condition: SharedCondition;
  private readonly barrier: SharedBarrier;
  private readonly channel: { postMessage(message: unknown): void; close(): void };
  private readonly executors: WorkerExecutor<RefinementWorkerRequest, null>[] = [];

  // Main thread: what was published of the tables
  private layoutSequence = 0;
  private publishedElementChunks = 0;
  private publishedLinkChunks = 0;
  private publishedListChunks = 0;
  private readonly publishedSegmentChunks: number[] = [];
  // Worker: its scene and state, from the first layout on
  private workerSetup: RefinementWorkerSetup | null = null;

  private constructor(request: RefinementWorkerRequest) {
    this.numberOfThreads = request.threads;
    this.worker = request.worker;
    this.control = request.control;
    this.values = request.values;
    // Views that follow the length of their growable buffers
    this.records = request.records.map((view: Float64Array): Float64Array => new Float64Array(view.buffer));
    this.itemRows = new Int32Array(request.itemRows.buffer);
    this.itemResults = new Int32Array(request.itemResults.buffer);
    this.forkTable = new Int32Array(request.forkTable.buffer);
    this.forkData = new Float64Array(request.forkData.buffer);
    this.pendingTasks = new Int32Array(request.pendingTasks.buffer);
    const wait = RefinementWorkers.WAIT_MILLISECONDS;
    this.nextItem = new SharedCounter(this.control, RefinementWorkers.NEXT_ITEM);
    this.mutex = new SharedLock(this.control, RefinementWorkers.LOCK, wait);
    this.condition = new SharedCondition(this.control, RefinementWorkers.CONDITION, this.mutex, wait);
    this.barrier = new SharedBarrier(this.control, RefinementWorkers.BARRIER_COUNT,
      RefinementWorkers.BARRIER_GENERATION, request.threads, wait, RefinementWorkers.FAILED);
    this.channel = new workerThreads.BroadcastChannel(request.channel);
    for (let k = 0; k <= GalerkinLinkListTable.MAXIMUM_CLASS; k++) {
      this.publishedSegmentChunks.push(0);
    }
  }

  /** Sets how the workers are created (normally a Node worker module) */
  public static setWorkerFactory(factory: RefinementWorkerFactory | null): void {
    RefinementWorkers.workerFactory = factory;
  }

  /**
  Sets what every worker runs after each refinement phase to give back the
  memory of its scratch, normally a garbage collection, or null for nothing
  */
  public static setMemoryReclaimer(reclaimer: (() => void) | null): void {
    RefinementWorkers.memoryReclaimer = reclaimer;
  }

  /** Called by the worker module, before it serves (RefinementWorkerRuntime) */
  public static join(request: RefinementWorkerRequest): void {
    const workers = new RefinementWorkers(request);
    RefinementWorkers.current = workers;
    RefinementWorkers.joined = true;
    // A worker that ends badly (i.e. a fatal error) must not leave the others
    // waiting for it
    process.on("exit", (code: number): void => {
      if (code !== 0) {
        workers.fail();
      }
    });
  }

  /** The worker failed (called by its worker module) */
  public static failWorker(): void {
    if (RefinementWorkers.current !== null) {
      RefinementWorkers.current.fail();
    }
  }

  /** True in a worker thread (not the main one) */
  public static isWorker(): boolean {
    return RefinementWorkers.joined;
  }

  /**
  Called before the first element of the solve is made: with parallel Jacobi
  over several threads, in the main thread, places the tables of the state in
  a SharedRegion (a worker keeps the heap: its own tables are only those of its
  initialization, replaced by the attached ones)
  */
  public static prepareAllocator(galerkinState: GalerkinState): void {
    if (RefinementWorkers.isWorker()
      || galerkinState.galerkinIterationMethod !== GalerkinIterationMethod.PARALLEL_JACOBI
      || galerkinState.numberOfThreads === 1
      || RefinementWorkers.workerFactory === null
      || !SharedMemorySupport.isAvailable()) {
      return;
    }
    if (galerkinState.hasElements() || galerkinState.getArrayAllocator() instanceof SharedArrayAllocator) {
      return;
    }
    galerkinState.setArrayAllocator(new SharedArrayAllocator(new SharedRegion()));
  }

  /**
  The threads of a parallel Jacobi iteration (main thread). The first call
  starts the workers; with one thread, or when the state is not shared (no
  worker factory, no shared memory), the main thread is the only worker
  */
  public static forThreads(numberOfThreads: number, galerkinState: GalerkinState): RefinementWorkers {
    const current = RefinementWorkers.current;
    if (current !== null) {
      return current;
    }

    let threads = numberOfThreads;
    if (threads > 1 && !(galerkinState.getArrayAllocator() instanceof SharedArrayAllocator)) {
      if (!RefinementWorkers.missingFactoryReported) {
        RefinementWorkers.missingFactoryReported = true;
        VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "RefinementWorkers::forThreads",
          "No parallel Jacobi workers can be created here: refining in one thread");
      }
      threads = 1;
    }

    const buffer = (bytes: number, maximumBytes: number): SharedArrayBuffer =>
      SharedMemorySupport.newBuffer(bytes, maximumBytes);
    const records: Float64Array[] = [];
    for (let w = 0; w < threads; w++) {
      records.push(new Float64Array(buffer(8 * 1024, RefinementWorkers.RECORD_MAXIMUM_BYTES)));
    }
    RefinementWorkers.channelCount++;
    const request: RefinementWorkerRequest = {
      worker: 0,
      threads,
      channel: "rpk-refinement-layout-" + String(process.pid) + "-" + String(RefinementWorkers.channelCount),
      control: SharedMemorySupport.newWords(RefinementWorkers.HEADER_SIZE + RefinementWorkers.WORDS_PER_WORKER * threads),
      values: new Float64Array(SharedMemorySupport.newBuffer(8 * (RefinementWorkers.VALUES_HEADER_SIZE + 2 * threads))),
      records,
      itemRows: new Int32Array(buffer(4 * 1024, RefinementWorkers.ITEM_ROWS_MAXIMUM_BYTES)),
      itemResults: new Int32Array(buffer(4 * 1024, RefinementWorkers.ITEM_RESULTS_MAXIMUM_BYTES)),
      forkTable: new Int32Array(buffer(4 * 1024, RefinementWorkers.FORK_TABLE_MAXIMUM_BYTES)),
      forkData: new Float64Array(buffer(8 * 1024, RefinementWorkers.FORK_DATA_MAXIMUM_BYTES)),
      pendingTasks: new Int32Array(buffer(4 * 1024, RefinementWorkers.PENDING_TASKS_MAXIMUM_BYTES)),
    };
    const workers = new RefinementWorkers(request);
    RefinementWorkers.current = workers;
    for (let w = 1; w < threads; w++) {
      const executor = RefinementWorkers.workerFactory!();
      workers.executors.push(executor);
      // Never answers while the program runs: the worker ends with it
      executor.execute({ ...request, worker: w }).catch((): void => {
        workers.fail();
      });
    }
    return workers;
  }

  /** The workers of this thread, or null */
  public static getCurrent(): RefinementWorkers | null {
    return RefinementWorkers.current;
  }

  /** Number of threads refining (the main one and the workers) */
  public getNumberOfWorkers(): number {
    return this.records.length;
  }

  /** The worker number of this thread: 0 for the main thread */
  public getWorker(): number {
    return this.worker;
  }

  public getControl(): Int32Array {
    return this.control;
  }

  /** The counter the items are taken from */
  public getNextItem(): SharedCounter {
    return this.nextItem;
  }

  public getRecordEvents(worker: number): Float64Array {
    return this.records[worker]!;
  }

  public getItemRows(): Int32Array {
    return this.itemRows;
  }

  public getItemResults(): Int32Array {
    return this.itemResults;
  }

  public getForkTable(): Int32Array {
    return this.forkTable;
  }

  public getForkData(): Float64Array {
    return this.forkData;
  }

  public getPendingTasks(): Int32Array {
    return this.pendingTasks;
  }

  /** The number of items of the iteration (after startIteration) */
  public getNumberOfItems(): number {
    return this.control[RefinementWorkers.NUMBER_OF_ITEMS]!;
  }

  /** The number of the element whose hierarchy is refined (after startIteration) */
  public getParentElement(): number {
    return this.control[RefinementWorkers.PARENT_ELEMENT]!;
  }

  /**
  Makes the growable buffer of the view hold at least the given number of
  elements (only the thread that writes it grows it)
  */
  public static ensureLength(view: Float64Array | Int32Array, length: number): void {
    if (!SharedMemorySupport.ensureLength(view, length)) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkers::ensureLength", "Parallel Jacobi shared memory exhausted");
    }
  }

  public lock(): void {
    this.mutex.lock();
  }

  public unlock(): void {
    this.mutex.unlock();
  }

  /** Condition.await: called with the lock, which it releases while waiting */
  public await(): void {
    this.condition.await();
  }

  public signal(): void {
    this.condition.signal();
  }

  public signalAll(): void {
    this.condition.signalAll();
  }

  /** A worker failed: the others stop */
  public fail(): void {
    Atomics.store(this.control, RefinementWorkers.FAILED, 1);
    this.condition.wakeAll();
    this.barrier.wakeAll();
    this.mutex.wakeAll();
  }

  public hasFailed(): boolean {
    return this.barrier.hasFailed();
  }

  private arrive(lastAction: (() => void) | null): void {
    if (!this.barrier.arrive(lastAction)) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkers::arrive", "A refinement worker failed");
    }
  }

  /**
  Main thread, start of an iteration: publishes the item rows (the links of
  the element lists, in the serial order), the refinement thresholds of the
  state, the number of the element refined and the new chunks of the tables,
  and lets the workers go
  @param input the input of the workers, asked for once (first iteration)
  */
  public startIteration(
    itemRows: number[],
    parentElement: GalerkinElement,
    galerkinState: GalerkinState,
    input: () => RefinementWorkerInputData,
  ): void {
    // All the workers wait for the iteration (and made their layout channel)
    this.arrive(null);

    const numberOfItems = itemRows.length;
    RefinementWorkers.ensureLength(this.itemRows, numberOfItems);
    for (let i = 0; i < numberOfItems; i++) {
      this.itemRows[i] = itemRows[i]!;
    }
    this.control[RefinementWorkers.NUMBER_OF_ITEMS] = numberOfItems;
    this.control[RefinementWorkers.PARENT_ELEMENT] = parentElement.getNumber();
    const values = this.values;
    values[RefinementWorkers.MINIMUM_AREA] = galerkinState.refinementMinimumArea;
    values[RefinementWorkers.RADIANCE_ERROR_THRESHOLD] = galerkinState.refinementRadianceErrorThreshold;
    values[RefinementWorkers.POWER_ERROR_THRESHOLD_NUMERATOR] = galerkinState.refinementPowerErrorThresholdNumerator;
    values[RefinementWorkers.MAX_DIRECT_POTENTIAL] = galerkinState.refinementMaxDirectPotential;
    values[RefinementWorkers.ITERATION_NUMBER] = galerkinState.iterationNumber;
    values[RefinementWorkers.MAX_DIRECT_IMPORTANCE] = galerkinState.getDirectPotentials()!.getMaximumImportance();
    if (this.getNumberOfWorkers() > 1) {
      this.publishLayout(galerkinState, input);
    }
    // Done here, by the main thread, while the workers wait at the next
    // barrier: an action given to arrive would be run only if the main thread
    // arrived last (the last thread runs its own action; the workers give
    // none), and otherwise the counters of the previous iteration would stay
    RefinementWorkers.ensureLength(this.itemResults, 4 * numberOfItems);
    this.nextItem.set(0);
    Atomics.store(this.control, RefinementWorkers.PENDING_COUNT, 0);
    Atomics.store(this.control, RefinementWorkers.RUNNING, 0);
    Atomics.store(this.control, RefinementWorkers.FORK_COUNT, 0);
    Atomics.store(this.control, RefinementWorkers.FORK_DATA_SIZE, 0);

    this.arrive(null);
  }

  private publishLayout(galerkinState: GalerkinState, input: () => RefinementWorkerInputData): void {
    const elements = galerkinState.getElements();
    const links = galerkinState.getLinks();
    const lists = galerkinState.getLinkLists();
    const elementChunks: Array<{ index: number; columns: GalerkinElementTableColumns }> = [];
    for (let i = this.publishedElementChunks; i < elements.getNumberOfChunks(); i++) {
      elementChunks.push({ index: i, columns: elements.getChunkColumns(i) });
    }
    this.publishedElementChunks = elements.getNumberOfChunks();
    const linkChunks: Array<{ index: number; columns: GalerkinLinkTableColumns }> = [];
    for (let i = this.publishedLinkChunks; i < links.getNumberOfChunks(); i++) {
      linkChunks.push({ index: i, columns: links.getChunkColumns(i) });
    }
    this.publishedLinkChunks = links.getNumberOfChunks();
    const listChunks: Array<{ index: number; columns: GalerkinLinkListTableChunk }> = [];
    for (let i = this.publishedListChunks; i < lists.getNumberOfChunks(); i++) {
      const chunk = lists.getChunk(i);
      if (chunk !== undefined) {
        listChunks.push({ index: i, columns: chunk });
      }
    }
    this.publishedListChunks = lists.getNumberOfChunks();
    const segmentChunks: Array<{ segmentClass: number; index: number; rows: Int32Array }> = [];
    for (let k = GalerkinLinkListTable.MINIMUM_CLASS; k <= GalerkinLinkListTable.MAXIMUM_CLASS; k++) {
      for (let i = this.publishedSegmentChunks[k]!; i < lists.getNumberOfSegmentChunks(k); i++) {
        segmentChunks.push({ segmentClass: k, index: i, rows: lists.getSegmentChunk(k, i) });
      }
      this.publishedSegmentChunks[k] = lists.getNumberOfSegmentChunks(k);
    }
    this.layoutSequence++;
    const layout: RefinementLayout = {
      sequence: this.layoutSequence,
      input: this.layoutSequence === 1 ? input() : null,
      coefficientsPerElement: elements.getCoefficientsPerElement(),
      coefficientsPerLink: links.getCoefficientsPerLink(),
      numberOfElements: elements.size(),
      elementChunks,
      linkChunks,
      listChunks,
      segmentChunks,
    };
    this.channel.postMessage(layout);
    Atomics.store(this.control, RefinementWorkers.LAYOUT_SEQUENCE, this.layoutSequence);
  }

  /**
  Worker, start of an iteration: waits for it, attaches the new chunks of the
  main thread's tables (the first time, makes its scene and state with the
  initializer) and takes the thresholds of the iteration
  */
  private startWorkerIteration(initializer: RefinementWorkerInitializer): RefinementWorkerSetup {
    this.arrive(null);
    this.arrive(null);
    const sequence = Atomics.load(this.control, RefinementWorkers.LAYOUT_SEQUENCE);
    while (this.layoutSequence < sequence) {
      const received = workerThreads.receiveMessageOnPort(this.channel);
      if (received === undefined) {
        if (this.hasFailed()) {
          VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkers::startWorkerIteration", "A refinement worker failed");
        }
        // The message is on its way
        Atomics.wait(this.control, RefinementWorkers.HEADER_SIZE - 1, 0, 1);
        continue;
      }
      this.attachLayout(received.message as RefinementLayout, initializer);
    }
    const setup = this.workerSetup;
    if (setup === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkers::startWorkerIteration", "No table layout for the worker");
    }
    const galerkinState = setup!.galerkinState;
    const values = this.values;
    galerkinState.refinementMinimumArea = values[RefinementWorkers.MINIMUM_AREA]!;
    galerkinState.refinementRadianceErrorThreshold = values[RefinementWorkers.RADIANCE_ERROR_THRESHOLD]!;
    galerkinState.refinementPowerErrorThresholdNumerator = values[RefinementWorkers.POWER_ERROR_THRESHOLD_NUMERATOR]!;
    galerkinState.refinementMaxDirectPotential = values[RefinementWorkers.MAX_DIRECT_POTENTIAL]!;
    galerkinState.iterationNumber = values[RefinementWorkers.ITERATION_NUMBER]!;
    // The direct potential maxima of the main thread's table (its values are
    // not read by the refinement)
    galerkinState.getDirectPotentials()!.setMaximums(
      values[RefinementWorkers.MAX_DIRECT_POTENTIAL]!, values[RefinementWorkers.MAX_DIRECT_IMPORTANCE]!);
    return setup!;
  }

  private attachLayout(layout: RefinementLayout, initializer: RefinementWorkerInitializer): void {
    if (layout.sequence !== this.layoutSequence + 1) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkers::attachLayout", "Parallel Jacobi table layouts out of order");
    }
    this.layoutSequence = layout.sequence;
    if (layout.sequence === 1) {
      // The attached tables of the main thread's state, then the worker's
      // scene and state over them
      if (layout.input === null) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkers::attachLayout", "The first table layout carries no worker input");
      }
      const elements = new GalerkinElementTable(layout.coefficientsPerElement, null);
      const links = new GalerkinLinkTable(layout.coefficientsPerLink, elements, null);
      const lists = new GalerkinLinkListTable(null);
      RefinementWorkers.attachChunks(layout, elements, links, lists);
      const setup = initializer(layout.input!, elements, links, lists);
      const galerkinState = setup.galerkinState;
      elements.setHandleFactory((number: number): GalerkinElement =>
        new GalerkinElement(galerkinState, number, elements, GalerkinElement.ATTACHED));
      this.workerSetup = setup;
      return;
    }
    const galerkinState = this.workerSetup!.galerkinState;
    RefinementWorkers.attachChunks(layout, galerkinState.getElements(), galerkinState.getLinks(), galerkinState.getLinkLists());
  }

  private static attachChunks(
    layout: RefinementLayout,
    elements: GalerkinElementTable,
    links: GalerkinLinkTable,
    lists: GalerkinLinkListTable,
  ): void {
    for (const chunk of layout.elementChunks) {
      elements.attachChunk(chunk.index, chunk.columns);
    }
    elements.setAttachedSize(layout.numberOfElements);
    for (const chunk of layout.linkChunks) {
      links.attachChunk(chunk.index, chunk.columns);
    }
    for (const chunk of layout.listChunks) {
      // A structured clone: the columns, without the prototype
      lists.attachChunk(chunk.index, new GalerkinLinkListTableChunk(
        chunk.columns.segmentClassCells, chunk.columns.segmentCells, chunk.columns.sizeCells));
    }
    for (const chunk of layout.segmentChunks) {
      lists.attachSegmentChunk(chunk.segmentClass, chunk.index, chunk.rows);
    }
  }

  /**
  End of the refinement phase of an iteration: publishes the size of this
  thread's record and its shadow ray counters, and waits for all the threads
  */
  public endRefinement(recordSize: number, shadowStatistics: RenderRayStatistics): void {
    const base = RefinementWorkers.HEADER_SIZE + RefinementWorkers.WORDS_PER_WORKER * this.worker;
    this.control[base + RefinementWorkers.RECORD_SIZE] = recordSize;
    const shadow = RefinementWorkers.VALUES_HEADER_SIZE + 2 * this.worker;
    this.values[shadow] = shadowStatistics.getShadowRays();
    this.values[shadow + 1] = shadowStatistics.getShadowCacheHits();
    this.arrive(null);
  }

  /** After endRefinement: the shadow ray counters of all the threads, in their order */
  public addShadowStatistics(shadowStatistics: RenderRayStatistics): void {
    // The counters in the order of RenderRayStatistics.exportCounters: rays,
    // shadow rays, shadow cache hits, reflected, refracted, transmitted
    const counters = new Float64Array(6);
    for (let w = 0; w < this.getNumberOfWorkers(); w++) {
      const shadow = RefinementWorkers.VALUES_HEADER_SIZE + 2 * w;
      counters[1] = this.values[shadow]!;
      counters[2] = this.values[shadow + 1]!;
      shadowStatistics.addCounters(counters);
    }
  }

  /**
  Worker: takes part in the refinement phase of every iteration
  (refinementPhase runs it, with the scene and state the initializer made from
  the first layout), until the program ends; never returns
  */
  public serve(
    initializer: RefinementWorkerInitializer,
    refinementPhase: (setup: RefinementWorkerSetup, parentElement: GalerkinElement) => void,
  ): never {
    for (;;) {
      const setup = this.startWorkerIteration(initializer);
      const elements = setup.galerkinState.getElements();
      const parentElement = elements.getElement(this.getParentElement())!;
      refinementPhase(setup, parentElement);
      elements.forgetTransientHandles();
      if (RefinementWorkers.memoryReclaimer !== null) {
        RefinementWorkers.memoryReclaimer();
      }
    }
  }
}
