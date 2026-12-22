import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import type { Scene } from "../../scene/Scene";
import type { RpkGeometry } from "../../skin/RpkGeometry";
import type { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable";
import { GalerkinLinkTable } from "../hierarchicalModel/GalerkinLinkTable";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { Interaction } from "../hierarchicalModel/Interaction";
import type { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace";
import type { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace";
import { RefinementWorkers } from "./RefinementWorkers";
import { HeapArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator";

/** Makes sure the element is regularly subdivided (committed or not, by the caller) */
export type RefinementSubdivider = (element: GalerkinElement) => void;

/**
What the refinement of one interaction did to shared state, recorded by a
parallel Jacobi worker instead of being done at once, so that it can be done
later in the serial order:
- SUBDIVISION: the element was regularly subdivided (or already was); its new
  children get their ids when the event is committed
- LINK: a refined interaction, created by the worker but not yet counted, to
  store with its receiver and transport light over
- FORK: the refinement of a sub-interaction left to another task (by its index
  in the scheduler); the events of that task go here

TypeScript adaptation: the workers share no objects (see RefinementWorkers),
so events are numbers in the shared record of their worker, which the main
thread reads when it commits (read). An element is named by the number of the
nearest of its ancestors (or itself) that is a row of the shared element table
(the sub-elements made during the refinement phase are UNCOMMITTED rows of
the scratch table of their thread) and the child numbers of the path from it;
a link by its two elements and its numbers (it is the interaction
Interaction.interactionDuplicate would create, but not counted). The C++
NODES_TOO_CLOSE event is not needed: the TypeScript form factor code does not
report that warning.
*/
export class RefinementEvent {
  public static readonly SUBDIVISION = 0;
  public static readonly LINK = 2;
  public static readonly FORK = 3;

  private kind = RefinementEvent.LINK;
  private receiver: GalerkinElement | null = null;
  private link: Interaction | null = null;
  private task = 0;

  public getKind(): number {
    return this.kind;
  }

  /** The subdivided element */
  public getReceiver(): GalerkinElement {
    return this.receiver!;
  }

  public getLink(): Interaction {
    return this.link!;
  }

  public getTask(): number {
    return this.task;
  }

  /**
  Writes the reference of an element at the end of the numbers
  */
  public static writeElement(numbers: number[], element: GalerkinElement): void {
    const start = numbers.length;
    let base: GalerkinElement = element;
    let depth = 0;
    numbers.push(0, 0);
    while (GalerkinElementTable.isScratchNumber(base.getNumber())) {
      numbers.push(base.getChildNumber());
      depth++;
      base = base.getParent() as GalerkinElement;
    }
    numbers[start] = base.getNumber();
    numbers[start + 1] = depth;
    // Child numbers from the base element down
    for (let i = start + 2, j = numbers.length - 1; i < j; i++, j--) {
      const t = numbers[i]!;
      numbers[i] = numbers[j]!;
      numbers[j] = t;
    }
  }

  /**
  The element of the reference at offset, subdivided along the path where it
  was not yet (by the subdivider: committed by the main thread's commit,
  uncommitted during the refinement phase)
  @param position in: offset of the reference; out: offset after it
  */
  public static readElement(
    numbers: Float64Array,
    position: number[],
    elements: GalerkinElementTable,
    subdivider: RefinementSubdivider,
  ): GalerkinElement {
    let offset = position[0]!;
    let element = elements.getElement(numbers[offset]!) ?? undefined;
    if (element === undefined) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementEvent::readElement", "Unknown element in a parallel Jacobi record");
    }
    const depth = numbers[offset + 1]!;
    offset += 2;
    for (let k = 0; k < depth; k++) {
      subdivider(element!);
      element = element!.getRegularSubElements()![numbers[offset++]!] as GalerkinElement;
    }
    position[0] = offset;
    return element!;
  }

  /**
  Main thread's commit: reads the event at the offset (creating, in the shared
  tables, the elements and the link it names)
  @return the offset of the next event
  */
  public read(numbers: Float64Array, offset: number, elements: GalerkinElementTable, subdivider: RefinementSubdivider): number {
    const position = [offset + 1];
    this.kind = numbers[offset]!;
    switch (this.kind) {
      case RefinementEvent.SUBDIVISION:
        this.receiver = RefinementEvent.readElement(numbers, position, elements, subdivider);
        break;
      case RefinementEvent.LINK: {
        const receiver = RefinementEvent.readElement(numbers, position, elements, subdivider);
        const source = RefinementEvent.readElement(numbers, position, elements, subdivider);
        // A row of the shared link table, not counted (the commit counts it
        // and keeps it with its receiver, as C++ does with the row of
        // Interaction.uncountedDuplicate)
        const link = Interaction.createWork(receiver.getGalerkinState());
        link.setReceiverElement(receiver);
        link.setSourceElement(source);
        let p = position[0]!;
        link.setNumberOfBasisFunctionsOnReceiver(numbers[p++]!);
        link.setNumberOfBasisFunctionsOnSource(numbers[p++]!);
        link.setNumberOfReceiverCubaturePositions(numbers[p++]!);
        link.setVisibility(numbers[p++]!);
        link.setDeltaK(numbers[p++]!);
        const n = numbers[p++]!;
        const K = link.getK();
        for (let i = 0; i < n; i++) {
          K[i] = numbers[p++]!;
        }
        if ((link.getNumberOfReceiverCubaturePositions() & 0xff) > 1) {
          VsdkLogger.reportMessage(link, VsdkLogger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
        }
        position[0] = p;
        this.link = link;
        break;
      }
      case RefinementEvent.FORK:
        this.task = numbers[position[0]!]!;
        position[0] = position[0]! + 1;
        break;
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementEvent::read", "Corrupt parallel Jacobi record");
    }
    return position[0]!;
  }
}

/**
The events of the interactions refined by one worker, in the order in which
the worker refined them (TypeScript: in the shared buffer of the worker, see
RefinementWorkers; an event is named by its offset there)
*/
export class RefinementRecord {
  private readonly events: Float64Array;
  private size = 0;
  private readonly scratch: number[] = [];

  public constructor(events: Float64Array) {
    this.events = events;
  }

  public getSize(): number {
    return this.size;
  }

  public clear(): void {
    this.size = 0;
  }

  private append(numbers: number[]): void {
    RefinementWorkers.ensureLength(this.events, this.size + numbers.length);
    const events = this.events;
    let s = this.size;
    for (let i = 0; i < numbers.length; i++) {
      events[s++] = numbers[i]!;
    }
    this.size = s;
    numbers.length = 0;
  }

  public addSubdivision(element: GalerkinElement): void {
    const numbers = this.scratch;
    numbers.push(RefinementEvent.SUBDIVISION);
    RefinementEvent.writeElement(numbers, element);
    this.append(numbers);
  }

  /**
  The link interactionDuplicate would make of the interaction
  */
  public addLink(interaction: Interaction): void {
    const numbers = this.scratch;
    numbers.push(RefinementEvent.LINK);
    RefinementEvent.writeElement(numbers, interaction.getReceiverElement());
    RefinementEvent.writeElement(numbers, interaction.getSourceElement());
    numbers.push(
      interaction.getNumberOfBasisFunctionsOnReceiver() ?? 0,
      interaction.getNumberOfBasisFunctionsOnSource() ?? 0,
      interaction.getNumberOfReceiverCubaturePositions() ?? 0,
      interaction.getVisibility() ?? 0,
      interaction.getDeltaK() ?? 0.0,
    );
    let n = (interaction.getNumberOfBasisFunctionsOnReceiver() & 0xff) * (interaction.getNumberOfBasisFunctionsOnSource() & 0xff);
    if (n <= 0) {
      n = 1;
    }
    numbers.push(n);
    const K = interaction.getK();
    for (let i = 0; i < n; i++) {
      numbers.push(K !== null && i < K.length ? (K[i] ?? 0.0) : 0.0);
    }
    this.append(numbers);
  }

  public addFork(task: number): void {
    const numbers = this.scratch;
    numbers.push(RefinementEvent.FORK, task);
    this.append(numbers);
  }
}

/**
A task of a parallel Jacobi iteration: one interaction of an element list
(refined as refineInteraction does), or a sub-interaction between two
elements forked by a subdivision (refined as refineSubInteraction does). Once
run by a worker, the result: whether a top-level interaction was refined
(replaced by the links of its events) and the range [firstEvent, endEvent) of
its events in the record of that worker
(TypeScript: the result is kept in the shared memory of the scheduler, which
fills it in when it hands the task out for the commit)
*/
export class RefinementTask {
  private readonly interaction: unknown;
  private readonly receiver: GalerkinElement | null;
  private readonly source: GalerkinElement | null;
  private readonly candidatesList: RpkGeometry[] | null;
  private readonly index: number;
  private worker = -1;
  private firstEvent = 0;
  private endEvent = 0;
  private refined = false;

  /**
  @param interaction an entry of an element list (an Interaction, or kept as it is)
  @param receiver, source, candidatesList those of a sub-interaction
  @param index of the item or of the forked task
  */
  public constructor(
    interaction: unknown,
    receiver: GalerkinElement | null,
    source: GalerkinElement | null,
    candidatesList: RpkGeometry[] | null,
    index: number,
  ) {
    this.interaction = interaction;
    this.receiver = receiver;
    this.source = source;
    this.candidatesList = candidatesList;
    this.index = index;
  }

  /** null for a sub-interaction */
  public getInteraction(): unknown {
    return this.interaction;
  }

  public getReceiver(): GalerkinElement {
    return this.receiver!;
  }

  public getSource(): GalerkinElement {
    return this.source!;
  }

  public getCandidatesList(): RpkGeometry[] | null {
    return this.candidatesList;
  }

  public getIndex(): number {
    return this.index;
  }

  public getWorker(): number {
    return this.worker;
  }

  public getFirstEvent(): number {
    return this.firstEvent;
  }

  public getEndEvent(): number {
    return this.endEvent;
  }

  public isRefined(): boolean {
    return this.refined;
  }

  public setResult(inWorker: number, inFirstEvent: number, inEndEvent: number, inRefined: boolean): void {
    this.worker = inWorker;
    this.firstEvent = inFirstEvent;
    this.endEvent = inEndEvent;
    this.refined = inRefined;
  }
}

/**
The tasks of a parallel Jacobi iteration. The items (interactions of the
element lists, fixed before the workers start) are handed out in chunks
through a SharedCounter, without locking; the sub-interactions forked by
subdivisions go to a locked stack. Subdivisions fork only once the items are
all handed out, while few forked tasks wait, so that the many cheap items of
the late iterations cost no lock, and the few expensive ones of the early
iterations are shared. Workers end when no item is left, no forked task waits
and none runs (a running task may fork more).
TypeScript: the counters, the lock, the condition, the item rows (links of the
shared link table), the results and the forked tasks (their elements as
RefinementEvent references) are in the shared memory of RefinementWorkers.
*/
export class RefinementScheduler {
  private static readonly NO_CANDIDATES = 0;
  private static readonly CLUSTERED_GEOMETRY = 1;
  private static readonly SCENE_GEOMETRY = 2;

  private readonly workers: RefinementWorkers;
  private readonly control: Int32Array;
  private readonly numberOfItems: number;
  private readonly chunk: number;
  private readonly forkThreshold: number;
  private readonly scene: Scene;
  private readonly galerkinState: GalerkinState;
  private readonly scratch: number[] = [];

  /**
  @param inChunk number of items handed out at once
  @param inForkThreshold sub-interactions are forked while fewer tasks wait
  */
  public constructor(
    inWorkers: RefinementWorkers,
    inChunk: number,
    inForkThreshold: number,
    inScene: Scene,
    inGalerkinState: GalerkinState,
  ) {
    this.workers = inWorkers;
    this.control = inWorkers.getControl();
    this.numberOfItems = inWorkers.getNumberOfItems();
    this.chunk = inChunk;
    this.forkThreshold = inForkThreshold;
    this.scene = inScene;
    this.galerkinState = inGalerkinState;
  }

  /**
  Hands out the next chunk of items, [range[0], range[1])
  @return false when all items were handed out
  */
  public takeItems(range: number[]): boolean {
    const nextItem = this.workers.getNextItem();
    if (nextItem.get() >= this.numberOfItems) {
      return false;
    }
    const start = nextItem.getAndAdd(this.chunk);
    if (start >= this.numberOfItems) {
      return false;
    }
    range[0] = start;
    range[1] = start + this.chunk < this.numberOfItems ? start + this.chunk : this.numberOfItems;
    return true;
  }

  /** The item: the link of its row, with a handle of this thread */
  public getItem(index: number): RefinementTask {
    const link = this.galerkinState.getLinks().getLink(this.workers.getItemRows()[index]!);
    return new RefinementTask(link, null, null, null, index);
  }

  /** After the workers ended: the item, with its result */
  public getItemWithResult(index: number): RefinementTask {
    const task = this.getItem(index);
    const results = this.workers.getItemResults();
    task.setResult(results[4 * index]!, results[4 * index + 1]!, results[4 * index + 2]!, results[4 * index + 3]! !== 0);
    return task;
  }

  /** Result of a task run by the calling worker */
  public setResult(task: RefinementTask, worker: number, firstEvent: number, endEvent: number, refined: boolean): void {
    const results = task.getInteraction() === null ? this.workers.getForkTable() : this.workers.getItemResults();
    const i = 4 * task.getIndex();
    results[i] = worker;
    results[i + 1] = firstEvent;
    results[i + 2] = endEvent;
    results[i + 3] = refined ? 1 : 0;
  }

  public wantsMoreTasks(): boolean {
    return this.workers.getNextItem().get() >= this.numberOfItems
      && Atomics.load(this.control, RefinementWorkers.PENDING_COUNT) < this.forkThreshold;
  }

  private candidatesKind(candidatesList: RpkGeometry[] | null): number {
    if (candidatesList === null) {
      return RefinementScheduler.NO_CANDIDATES;
    }
    if (candidatesList === this.scene.clusteredGeometryList) {
      return RefinementScheduler.CLUSTERED_GEOMETRY;
    }
    if (candidatesList === this.scene.geometryList) {
      return RefinementScheduler.SCENE_GEOMETRY;
    }
    VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementScheduler::fork", "Culled candidate lists can not be forked");
    return RefinementScheduler.NO_CANDIDATES;
  }

  private candidatesOfKind(kind: number): RpkGeometry[] | null {
    switch (kind) {
      case RefinementScheduler.CLUSTERED_GEOMETRY:
        return this.scene.clusteredGeometryList;
      case RefinementScheduler.SCENE_GEOMETRY:
        return this.scene.geometryList;
      default:
        return null;
    }
  }

  /**
  @return the index of the new forked task
  */
  public fork(receiver: GalerkinElement, source: GalerkinElement, candidatesList: RpkGeometry[] | null): number {
    const numbers = this.scratch;
    numbers.push(this.candidatesKind(candidatesList));
    RefinementEvent.writeElement(numbers, receiver);
    RefinementEvent.writeElement(numbers, source);

    const workers = this.workers;
    const control = this.control;
    workers.lock();
    const index = control[RefinementWorkers.FORK_COUNT]!;
    const dataOffset = control[RefinementWorkers.FORK_DATA_SIZE]!;
    const forkData = workers.getForkData();
    RefinementWorkers.ensureLength(forkData, dataOffset + numbers.length);
    for (let i = 0; i < numbers.length; i++) {
      forkData[dataOffset + i] = numbers[i]!;
    }
    control[RefinementWorkers.FORK_DATA_SIZE] = dataOffset + numbers.length;
    numbers.length = 0;
    const forkTable = workers.getForkTable();
    RefinementWorkers.ensureLength(forkTable, 4 * (index + 1));
    forkTable[4 * index] = -1;
    forkTable[4 * index + 1] = dataOffset; // Until the task is run
    control[RefinementWorkers.FORK_COUNT] = index + 1;
    const pendingCount = control[RefinementWorkers.PENDING_COUNT]!;
    const pendingTasks = workers.getPendingTasks();
    RefinementWorkers.ensureLength(pendingTasks, pendingCount + 1);
    pendingTasks[pendingCount] = index;
    Atomics.add(control, RefinementWorkers.PENDING_COUNT, 1);
    workers.signal();
    workers.unlock();
    return index;
  }

  /**
  Takes a forked task, waiting for one while other tasks run (call it once
  all items were handed out, and done() after running the task)
  @param subdivider subdivides (uncommitted) the elements of the task in this thread
  @return the task, or null when all are done (or a worker failed)
  */
  public takeForked(subdivider: RefinementSubdivider): RefinementTask | null {
    const workers = this.workers;
    const control = this.control;
    workers.lock();
    while (control[RefinementWorkers.PENDING_COUNT] === 0 && control[RefinementWorkers.RUNNING]! > 0 && !workers.hasFailed()) {
      workers.await();
    }
    let index = -1;
    let dataOffset = 0;
    if (control[RefinementWorkers.PENDING_COUNT]! > 0 && !workers.hasFailed()) {
      const pendingCount = control[RefinementWorkers.PENDING_COUNT]! - 1;
      index = workers.getPendingTasks()[pendingCount]!;
      dataOffset = workers.getForkTable()[4 * index + 1]!;
      Atomics.sub(control, RefinementWorkers.PENDING_COUNT, 1);
      control[RefinementWorkers.RUNNING] = control[RefinementWorkers.RUNNING]! + 1;
    }
    else {
      workers.signalAll();
    }
    workers.unlock();
    if (index < 0) {
      return null;
    }

    // The elements of the task, in this thread
    const forkData = workers.getForkData();
    const candidatesList = this.candidatesOfKind(forkData[dataOffset]!);
    const position = [dataOffset + 1];
    const elements = this.galerkinState.getElements();
    const receiver = RefinementEvent.readElement(forkData, position, elements, subdivider);
    const source = RefinementEvent.readElement(forkData, position, elements, subdivider);
    return new RefinementTask(null, receiver, source, candidatesList, index);
  }

  /** Called by a worker before running a chunk of items, which may fork */
  public startItems(): void {
    this.workers.lock();
    this.control[RefinementWorkers.RUNNING] = this.control[RefinementWorkers.RUNNING]! + 1;
    this.workers.unlock();
  }

  /** The forked task or chunk of items of the calling worker is done */
  public done(): void {
    const workers = this.workers;
    const control = this.control;
    workers.lock();
    control[RefinementWorkers.RUNNING] = control[RefinementWorkers.RUNNING]! - 1;
    if (control[RefinementWorkers.RUNNING] === 0 && control[RefinementWorkers.PENDING_COUNT] === 0) {
      workers.signalAll();
    }
    workers.unlock();
  }

  /** The calling worker failed: the others stop */
  public fail(): void {
    const workers = this.workers;
    workers.lock();
    this.control[RefinementWorkers.RUNNING] = this.control[RefinementWorkers.RUNNING]! - 1;
    workers.getNextItem().set(this.numberOfItems);
    workers.fail();
    workers.signalAll();
    workers.unlock();
  }

  public hasFailed(): boolean {
    return this.workers.hasFailed();
  }

  /** After the workers ended (only its result is known) */
  public getForked(index: number): RefinementTask {
    const forkTable = this.workers.getForkTable();
    const task = new RefinementTask(null, null, null, null, index);
    task.setResult(forkTable[4 * index]!, forkTable[4 * index + 1]!, forkTable[4 * index + 2]!, false);
    return task;
  }
}

/**
An element whose interactions are refined in a parallel Jacobi iteration: its
tasks are numberOfItems consecutive ones from firstItem, in the order of its
interaction list when the iteration starts
*/
export class RefinementGroup {
  private readonly element: GalerkinElement;
  private readonly firstItem: number;
  private readonly numberOfItems: number;

  public constructor(inElement: GalerkinElement, inFirstItem: number, inNumberOfItems: number) {
    this.element = inElement;
    this.firstItem = inFirstItem;
    this.numberOfItems = inNumberOfItems;
  }

  public getElement(): GalerkinElement {
    return this.element;
  }

  public getFirstItem(): number {
    return this.firstItem;
  }

  public getNumberOfItems(): number {
    return this.numberOfItems;
  }
}

/**
Mutable scratch of one thread of hierarchical refinement. The serial solver
uses the scene's query workspace, the solver's form factor and scratch
visibility workspaces and no record: light transport and interaction storage
are done at once. A parallel Jacobi thread has its own form factor and scratch
visibility (Z-visibility clustering only) scratch, a record receiving what is
to be done later in the serial order and the scheduler of the tasks.
Nothing is owned.
TypeScript: there is no subdivision lock. A parallel Jacobi thread subdivides
into a scratch element table of its own (GalerkinElement.UNCOMMITTED rows),
and its work links are rows of a scratch link table of its own, so that the
refinement phase writes nothing shared; dropUncommitted forgets them after
the phase. A thread uses the query workspace of its scene (no other thread
uses it).
*/
export class RefinementWorkspace {
  private readonly sceneQueryWorkspace: SceneQueryWorkspace | null;
  private readonly formFactorWorkspace: FormFactorWorkspace;
  private readonly scratchVisibilityWorkspace: ScratchVisibilityWorkspace | null;
  private readonly record: RefinementRecord | null;
  private readonly scheduler: RefinementScheduler | null;
  private readonly scratchElements: GalerkinElementTable | null;
  private readonly scratchLinks: GalerkinLinkTable | null;
  private readonly uncommittedParents: GalerkinElement[] = [];
  private readonly subdivider: RefinementSubdivider;
  private readonly epsilon: number;

  /**
  @param inGalerkinState the state whose tables the scratch tables extend
  (parallel Jacobi only: with a record), or null
  @param inEpsilon tolerance of the uncommitted subdivisions (TypeScript only:
  they are made by the subdivider callback of the event readers)
  */
  public constructor(
    inSceneQueryWorkspace: SceneQueryWorkspace | null,
    inFormFactorWorkspace: FormFactorWorkspace,
    inScratchVisibilityWorkspace: ScratchVisibilityWorkspace | null,
    inRecord: RefinementRecord | null,
    inScheduler: RefinementScheduler | null,
    inGalerkinState: GalerkinState | null,
    inEpsilon: number,
  ) {
    this.epsilon = inEpsilon;
    this.sceneQueryWorkspace = inSceneQueryWorkspace;
    this.formFactorWorkspace = inFormFactorWorkspace;
    this.scratchVisibilityWorkspace = inScratchVisibilityWorkspace;
    this.record = inRecord;
    this.scheduler = inScheduler;
    if (inRecord !== null && inGalerkinState !== null) {
      const elements = inGalerkinState.getElements();
      this.scratchElements = new GalerkinElementTable(
        elements.getCoefficientsPerElement(), HeapArrayAllocator.getInstance(), elements);
      this.scratchLinks = new GalerkinLinkTable(
        inGalerkinState.getLinks().getCoefficientsPerLink(), this.scratchElements, HeapArrayAllocator.getInstance());
    }
    else {
      this.scratchElements = null;
      this.scratchLinks = null;
    }
    this.subdivider = (element: GalerkinElement): void => {
      this.subdivideUncommitted(element, this.epsilon);
    };
  }

  public getSceneQueryWorkspace(): SceneQueryWorkspace | null {
    return this.sceneQueryWorkspace;
  }

  public getFormFactorWorkspace(): FormFactorWorkspace {
    return this.formFactorWorkspace;
  }

  /** null unless the clustering strategy is Z-visibility */
  public getScratchVisibilityWorkspace(): ScratchVisibilityWorkspace | null {
    return this.scratchVisibilityWorkspace;
  }

  /** null for the serial solver */
  public getRecord(): RefinementRecord | null {
    return this.record;
  }

  /** null for the serial solver */
  public getScheduler(): RefinementScheduler | null {
    return this.scheduler;
  }

  /** Subdivides an element of a forked task uncommitted, in this thread */
  public getSubdivider(): RefinementSubdivider {
    return this.subdivider;
  }

  /**
  A cleared work link (refineSubInteraction): a row of the scratch link table
  of a parallel Jacobi thread, else of the state's link table; give it back
  with Interaction.releaseWork
  */
  public createWorkLink(galerkinState: GalerkinState): Interaction {
    if (this.scratchLinks !== null) {
      return this.scratchLinks.allocate();
    }
    return Interaction.createWork(galerkinState);
  }

  /**
  Regular subdivision of an element during a parallel Jacobi refinement
  phase: the new children are UNCOMMITTED rows of the scratch table of this
  thread (only the handle of the element points at them), until the commit
  makes the committed ones
  */
  public subdivideUncommitted(element: GalerkinElement, epsilon: number): void {
    if (element.getRegularSubElements() !== null) {
      return;
    }
    element.regularSubDivideUncommitted(this.scratchElements!, epsilon);
    this.uncommittedParents.push(element);
  }

  /** After the refinement phase: the elements forget their uncommitted children */
  public dropUncommitted(): void {
    for (let i = 0; i < this.uncommittedParents.length; i++) {
      this.uncommittedParents[i]!.forgetRegularSubElements();
    }
    this.uncommittedParents.length = 0;
  }
}
