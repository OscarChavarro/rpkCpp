import type { ArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/ArrayAllocator";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import type { GalerkinElement } from "./GalerkinElement";

/**
The typed array columns of one chunk of rows of a GalerkinElementTable, as a
plain object: what the owner of a shared table sends to the parallel Jacobi
workers (a structured clone of views over SharedArrayBuffers shares their
memory) so that they attach the chunk (GalerkinElementTable.attachChunk)
*/
export interface GalerkinElementTableColumns {
  readonly radianceCells: Float64Array;
  readonly receivedRadianceCells: Float64Array;
  readonly unShotRadianceCells: Float64Array | null;
  readonly edCells: Float64Array;
  readonly rdCells: Float64Array;
  readonly areaCells: Float64Array;
  readonly minimumAreaCells: Float64Array;
  readonly blockerSizeCells: Float64Array;
  readonly potentialCells: Float64Array;
  readonly receivedPotentialCells: Float64Array;
  readonly unShotPotentialCells: Float64Array;
  readonly directPotentialCells: Float64Array;
  readonly flagsCells: Uint8Array;
  readonly basisSizeCells: Uint8Array;
  readonly basisUsedCells: Uint8Array;
  readonly childNumberCells: Uint8Array;
  readonly hasUnShotRadianceCells: Uint8Array;
  readonly numberOfPatchesCells: Int32Array;
  readonly parentCells: Int32Array;
  readonly firstRegularChildCells: Int32Array;
}

/**
The columns of one chunk of rows of a GalerkinElementTable, and the handles
of its rows
*/
class GalerkinElementTableChunk {
  // Colour columns: three cells (r, g, b) per colour, through the ArrayAllocator
  public readonly radianceCells: Float64Array;
  public readonly receivedRadianceCells: Float64Array;
  public unShotRadianceCells: Float64Array | null; // Allocated when a row of the chunk asks for it
  public readonly edCells: Float64Array;
  public readonly rdCells: Float64Array;
  // Scalar columns
  public readonly areaCells: Float64Array;
  public readonly minimumAreaCells: Float64Array;
  public readonly blockerSizeCells: Float64Array;
  public readonly potentialCells: Float64Array;
  public readonly receivedPotentialCells: Float64Array;
  public readonly unShotPotentialCells: Float64Array;
  public readonly directPotentialCells: Float64Array;
  public readonly flagsCells: Uint8Array;
  public readonly basisSizeCells: Uint8Array;
  public readonly basisUsedCells: Uint8Array;
  public readonly childNumberCells: Uint8Array;
  public readonly hasUnShotRadianceCells: Uint8Array;
  public readonly numberOfPatchesCells: Int32Array;
  public readonly parentCells: Int32Array;
  public readonly firstRegularChildCells: Int32Array;
  public readonly handleCells: Array<GalerkinElement | null>;

  public constructor(columns: GalerkinElementTableColumns) {
    this.radianceCells = columns.radianceCells;
    this.receivedRadianceCells = columns.receivedRadianceCells;
    this.unShotRadianceCells = columns.unShotRadianceCells;
    this.edCells = columns.edCells;
    this.rdCells = columns.rdCells;
    this.areaCells = columns.areaCells;
    this.minimumAreaCells = columns.minimumAreaCells;
    this.blockerSizeCells = columns.blockerSizeCells;
    this.potentialCells = columns.potentialCells;
    this.receivedPotentialCells = columns.receivedPotentialCells;
    this.unShotPotentialCells = columns.unShotPotentialCells;
    this.directPotentialCells = columns.directPotentialCells;
    this.flagsCells = columns.flagsCells;
    this.basisSizeCells = columns.basisSizeCells;
    this.basisUsedCells = columns.basisUsedCells;
    this.childNumberCells = columns.childNumberCells;
    this.hasUnShotRadianceCells = columns.hasUnShotRadianceCells;
    this.numberOfPatchesCells = columns.numberOfPatchesCells;
    this.parentCells = columns.parentCells;
    this.firstRegularChildCells = columns.firstRegularChildCells;
    this.handleCells = new Array<GalerkinElement | null>(GalerkinElementTable.CHUNK_SIZE).fill(null);
  }

  public static allocate(allocator: ArrayAllocator, coefficientsPerElement: number): GalerkinElementTableChunk {
    const size = GalerkinElementTable.CHUNK_SIZE;
    return new GalerkinElementTableChunk({
      radianceCells: allocator.allocateFloat64(size * coefficientsPerElement * 3),
      receivedRadianceCells: allocator.allocateFloat64(size * coefficientsPerElement * 3),
      unShotRadianceCells: null,
      edCells: allocator.allocateFloat64(size * 3),
      rdCells: allocator.allocateFloat64(size * 3),
      areaCells: allocator.allocateFloat64(size),
      minimumAreaCells: allocator.allocateFloat64(size),
      blockerSizeCells: allocator.allocateFloat64(size),
      potentialCells: allocator.allocateFloat64(size),
      receivedPotentialCells: allocator.allocateFloat64(size),
      unShotPotentialCells: allocator.allocateFloat64(size),
      directPotentialCells: allocator.allocateFloat64(size),
      flagsCells: allocator.allocateUint8(size),
      basisSizeCells: allocator.allocateUint8(size),
      basisUsedCells: allocator.allocateUint8(size),
      childNumberCells: allocator.allocateUint8(size),
      hasUnShotRadianceCells: allocator.allocateUint8(size),
      numberOfPatchesCells: allocator.allocateInt32(size),
      parentCells: allocator.allocateInt32(size),
      firstRegularChildCells: allocator.allocateInt32(size),
    });
  }

  /** The typed array columns (not the handles) */
  public getColumns(): GalerkinElementTableColumns {
    return {
      radianceCells: this.radianceCells,
      receivedRadianceCells: this.receivedRadianceCells,
      unShotRadianceCells: this.unShotRadianceCells,
      edCells: this.edCells,
      rdCells: this.rdCells,
      areaCells: this.areaCells,
      minimumAreaCells: this.minimumAreaCells,
      blockerSizeCells: this.blockerSizeCells,
      potentialCells: this.potentialCells,
      receivedPotentialCells: this.receivedPotentialCells,
      unShotPotentialCells: this.unShotPotentialCells,
      directPotentialCells: this.directPotentialCells,
      flagsCells: this.flagsCells,
      basisSizeCells: this.basisSizeCells,
      basisUsedCells: this.basisUsedCells,
      childNumberCells: this.childNumberCells,
      hasUnShotRadianceCells: this.hasUnShotRadianceCells,
      numberOfPatchesCells: this.numberOfPatchesCells,
      parentCells: this.parentCells,
      firstRegularChildCells: this.firstRegularChildCells,
    };
  }
}

/**
The elements of a Galerkin solve as a flat table: one row per element number,
the columns being the Galerkin data of the element (the element layout of
`doc/gpuPlanResidentSolver.md` as far as the current solver needs it, step 11
of `doc/typeScriptSharedMemoryAllocationPlan.md`):

- radiance, received radiance and un-shot radiance: a fixed number of
  coefficients per row (the basis size of the largest basis of the basis type
  of the solve), three doubles per coefficient; the un-shot column of a chunk
  is allocated only when a row of it asks for un-shot radiance
- Ed (diffuse emittance) and Rd (reflectance)
- area, minimum area, blocker size and the four potentials (total,
  received, un-shot, direct)
- flags (ElementFlags), basis size, basis used, child number (position in the
  regular parent), whether the row has un-shot radiance
- the number of patches of a cluster, the parent number and the number of the
  first regular child (-1 when there is none; the four regular children of an
  element have consecutive numbers, see reserve)

A GalerkinElement is the handle of one row: the table keeps, per number, its
handle (getElement). Rows live in chunks that never move; numbers are not
reused: a released row stays allocated, with no handle, until the table is
dropped.

All the columns, colours included, are typed arrays allocated through the
ArrayAllocator, so that a SharedArrayAllocator can place them in shared
memory. C++ builds ColorRgb objects over the doubles of the colour columns;
TypeScript reads and writes them through ColorRgbCell views, which the
handles (GalerkinElement) make once and keep.

TypeScript: `reserve`, `attach`, `release` and `setHasUnShotRadiance` take no
lock: only the thread that owns the table (the main thread) changes it. In
parallel Jacobi (step 11.2) the owner's table lives in a SharedRegion; each
worker has an attached table (no allocator) over the same chunks
(attachChunk, setAttachedSize) with its own handles. The rows of new
elements are reserved by the owner only, in the serial order of the commit,
so that a number means the same element in every thread. During the
refinement phase each thread subdivides into a scratch table of its own
(firstNumber SCRATCH_FIRST_NUMBER, numbers below it resolved by the base
table), dropped after the phase.
*/
export class GalerkinElementTable {
  public static readonly CHUNK_BITS = 14;
  public static readonly CHUNK_SIZE = 1 << GalerkinElementTable.CHUNK_BITS;
  public static readonly CHUNK_MASK = GalerkinElementTable.CHUNK_SIZE - 1;
  public static readonly MAXIMUM_CHUNKS = 1 << 16;
  /** First number of a scratch table: above every number of a table (MAXIMUM_CHUNKS << CHUNK_BITS) */
  public static readonly SCRATCH_FIRST_NUMBER = 1 << 30;

  private readonly coefficientsPerElement: number;
  private readonly allocator: ArrayAllocator | null;
  private readonly chunks: GalerkinElementTableChunk[] = [];
  private readonly firstNumber: number;
  private readonly base: GalerkinElementTable | null;
  private rowCount = 0;
  private liveCount = 0;
  // Attached table (parallel Jacobi worker): makes the handles of the rows on
  // demand, and remembers them to forget them after each refinement phase
  private handleFactory: ((number: number) => GalerkinElement) | null = null;
  private readonly transientNumbers: number[] = [];
  private readonly materialized: GalerkinElement[] = [];

  /**
  @param inAllocator null for a table whose chunks are attached (attachChunk)
  @param inBase for a scratch table: the table of the numbers below
  SCRATCH_FIRST_NUMBER, which getElement resolves there
  */
  public constructor(
    inCoefficientsPerElement: number,
    inAllocator: ArrayAllocator | null,
    inBase: GalerkinElementTable | null = null,
  ) {
    this.coefficientsPerElement = inCoefficientsPerElement;
    this.allocator = inAllocator;
    this.base = inBase;
    this.firstNumber = inBase === null ? 0 : GalerkinElementTable.SCRATCH_FIRST_NUMBER;
  }

  /** True for a scratch table (see the constructor) */
  public isScratch(): boolean {
    return this.base !== null;
  }

  /** True when the number is a row of a scratch table */
  public static isScratchNumber(number: number): boolean {
    return number >= GalerkinElementTable.SCRATCH_FIRST_NUMBER;
  }

  public getNumberOfChunks(): number {
    return this.chunks.length;
  }

  /** The typed array columns of the chunk, to send to an attached table */
  public getChunkColumns(chunkIndex: number): GalerkinElementTableColumns {
    return this.chunks[chunkIndex]!.getColumns();
  }

  /**
  An attached table takes the chunk of the owner's table (a new chunk, or the
  un-shot column it got since)
  */
  public attachChunk(chunkIndex: number, columns: GalerkinElementTableColumns): void {
    if (chunkIndex < this.chunks.length) {
      this.chunks[chunkIndex]!.unShotRadianceCells = columns.unShotRadianceCells;
      return;
    }
    if (chunkIndex !== this.chunks.length) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "GalerkinElementTable::attachChunk", "Chunks attached out of order");
    }
    this.chunks.push(new GalerkinElementTableChunk(columns));
  }

  /** True for an attached table (no allocator, not a scratch table) */
  public isAttached(): boolean {
    return this.allocator === null && this.base === null;
  }

  /**
  An attached table: getElement makes the handle of a row without one with
  the factory (a GalerkinElement ATTACHED handle, which attaches itself)
  */
  public setHandleFactory(factory: ((number: number) => GalerkinElement) | null): void {
    this.handleFactory = factory;
  }

  /** An attached handle made its regular sub-elements on demand */
  public noteMaterialized(element: GalerkinElement): void {
    this.materialized.push(element);
  }

  /**
  An attached table, after a refinement phase: forgets the handles made on
  demand, and the sub-element handles made on demand by the others, so that a
  worker holds handles only for the elements of one phase (and those of the
  elements of the initialization, made once, which carry the scene objects)
  */
  public forgetTransientHandles(): void {
    for (let i = 0; i < this.materialized.length; i++) {
      this.materialized[i]!.forgetRegularSubElements();
    }
    this.materialized.length = 0;
    for (let i = 0; i < this.transientNumbers.length; i++) {
      const number = this.transientNumbers[i]!;
      this.chunk(number).handleCells[number & GalerkinElementTable.CHUNK_MASK] = null;
      this.liveCount--;
    }
    this.transientNumbers.length = 0;
  }

  /** An attached table: the number of rows of the owner's table */
  public setAttachedSize(size: number): void {
    this.rowCount = size;
  }

  /**
  Allocates count consecutive cleared rows, without handles, and returns
  the first number
  */
  public reserve(count: number): number {
    const first = this.firstNumber + this.rowCount;
    for (let i = 0; i < count; i++) {
      const number = this.firstNumber + this.rowCount;
      const chunkIndex = this.rowCount >> GalerkinElementTable.CHUNK_BITS;
      if (chunkIndex >= GalerkinElementTable.MAXIMUM_CHUNKS) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "GalerkinElementTable::reserve", "Too many Galerkin elements");
      }
      if (chunkIndex >= this.chunks.length) {
        this.chunks.push(GalerkinElementTableChunk.allocate(this.allocator!, this.coefficientsPerElement));
      }
      this.rowCount++;
      this.clearRow(number);
    }
    return first;
  }

  /** Binds the handle of a reserved row */
  public attach(number: number, element: GalerkinElement): void {
    this.chunk(number).handleCells[number & GalerkinElementTable.CHUNK_MASK] = element;
    this.liveCount++;
  }

  /** Forgets the handle of the row (its number is not reused) */
  public release(number: number): void {
    if (number >= this.firstNumber && number < this.firstNumber + this.rowCount
      && this.chunk(number).handleCells[number & GalerkinElementTable.CHUNK_MASK] !== null) {
      this.chunk(number).handleCells[number & GalerkinElementTable.CHUNK_MASK] = null;
      this.liveCount--;
    }
  }

  /** @return the handle of the number, or null after release */
  public getElement(number: number): GalerkinElement | null {
    if (number < this.firstNumber) {
      return this.base!.getElement(number);
    }
    if (this.handleFactory !== null && number >= 0 && number < this.rowCount
      && this.chunk(number).handleCells[number & GalerkinElementTable.CHUNK_MASK] === null) {
      this.transientNumbers.push(number);
      return this.handleFactory(number);
    }
    return this.chunk(number).handleCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  /** @return how many numbers were given */
  public size(): number {
    return this.rowCount;
  }

  /** @return how many rows have a handle */
  public getNumberOfLiveElements(): number {
    return this.liveCount;
  }

  /** @return the largest number of radiance coefficients of a row */
  public getCoefficientsPerElement(): number {
    return this.coefficientsPerElement;
  }

  /** The radiance column of the chunk of the row (see getCoefficientOffset) */
  public getRadianceCells(number: number): Float64Array {
    return this.chunk(number).radianceCells;
  }

  /** The received radiance column of the chunk of the row (see getCoefficientOffset) */
  public getReceivedRadianceCells(number: number): Float64Array {
    return this.chunk(number).receivedRadianceCells;
  }

  /**
  The un-shot radiance column of the chunk of the row (see
  getCoefficientOffset), or null when the row has no un-shot radiance
  */
  public getUnShotRadianceCells(number: number): Float64Array | null {
    const rowChunk = this.chunk(number);
    if (rowChunk.hasUnShotRadianceCells[number & GalerkinElementTable.CHUNK_MASK] === 0) {
      return null;
    }
    return rowChunk.unShotRadianceCells;
  }

  /**
  Offset of the first cell (r of coefficient 0) of the row in the radiance
  columns; coefficient i is at offset + 3 i
  */
  public getCoefficientOffset(number: number): number {
    return (number & GalerkinElementTable.CHUNK_MASK) * this.coefficientsPerElement * 3;
  }

  public hasUnShotRadiance(number: number): boolean {
    return this.chunk(number).hasUnShotRadianceCells[number & GalerkinElementTable.CHUNK_MASK] !== 0;
  }

  /**
  Gives (with cleared coefficients) or takes the un-shot radiance of the row;
  the coefficients are kept while the row keeps it
  */
  public setHasUnShotRadiance(number: number, value: boolean): void {
    const rowChunk = this.chunk(number);
    const index = number & GalerkinElementTable.CHUNK_MASK;
    if (!value) {
      rowChunk.hasUnShotRadianceCells[index] = 0;
      return;
    }
    if (rowChunk.unShotRadianceCells === null) {
      rowChunk.unShotRadianceCells = this.allocator!.allocateFloat64(
        GalerkinElementTable.CHUNK_SIZE * this.coefficientsPerElement * 3);
    }
    if (rowChunk.hasUnShotRadianceCells[index] === 0) {
      const first = this.getCoefficientOffset(number);
      rowChunk.unShotRadianceCells.fill(0.0, first, first + this.coefficientsPerElement * 3);
      rowChunk.hasUnShotRadianceCells[index] = 1;
    }
  }

  /** The Ed column of the chunk of the row (see getColorOffset) */
  public getEdCells(number: number): Float64Array {
    return this.chunk(number).edCells;
  }

  /** The Rd column of the chunk of the row (see getColorOffset) */
  public getRdCells(number: number): Float64Array {
    return this.chunk(number).rdCells;
  }

  /** Offset of the r cell of the row in the Ed and Rd columns */
  public getColorOffset(number: number): number {
    return (number & GalerkinElementTable.CHUNK_MASK) * 3;
  }

  /** Copies the colour into the Ed cells of the row */
  public setEd(number: number, value: ColorRgbMutable): void {
    GalerkinElementTable.copyColor(this.chunk(number).edCells, this.getColorOffset(number), value);
  }

  /** Copies the colour into the Rd cells of the row */
  public setRd(number: number, value: ColorRgbMutable): void {
    GalerkinElementTable.copyColor(this.chunk(number).rdCells, this.getColorOffset(number), value);
  }

  private static copyColor(cells: Float64Array, offset: number, value: ColorRgbMutable): void {
    const r = value.r;
    const g = value.g;
    const b = value.b;
    cells[offset] = r;
    cells[offset + 1] = g;
    cells[offset + 2] = b;
  }

  public getArea(number: number): number {
    return this.chunk(number).areaCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setArea(number: number, value: number): void {
    this.chunk(number).areaCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getMinimumArea(number: number): number {
    return this.chunk(number).minimumAreaCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setMinimumArea(number: number, value: number): void {
    this.chunk(number).minimumAreaCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getBlockerSize(number: number): number {
    return this.chunk(number).blockerSizeCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setBlockerSize(number: number, value: number): void {
    this.chunk(number).blockerSizeCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getPotential(number: number): number {
    return this.chunk(number).potentialCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setPotential(number: number, value: number): void {
    this.chunk(number).potentialCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getReceivedPotential(number: number): number {
    return this.chunk(number).receivedPotentialCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setReceivedPotential(number: number, value: number): void {
    this.chunk(number).receivedPotentialCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getUnShotPotential(number: number): number {
    return this.chunk(number).unShotPotentialCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setUnShotPotential(number: number, value: number): void {
    this.chunk(number).unShotPotentialCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getDirectPotential(number: number): number {
    return this.chunk(number).directPotentialCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setDirectPotential(number: number, value: number): void {
    this.chunk(number).directPotentialCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  /** 0..255 (unsigned char, as the C++ getter) */
  public getFlags(number: number): number {
    return this.chunk(number).flagsCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setFlags(number: number, value: number): void {
    this.chunk(number).flagsCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getBasisSize(number: number): number {
    return this.chunk(number).basisSizeCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setBasisSize(number: number, value: number): void {
    this.chunk(number).basisSizeCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getBasisUsed(number: number): number {
    return this.chunk(number).basisUsedCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setBasisUsed(number: number, value: number): void {
    this.chunk(number).basisUsedCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  /** Signed, as the C++ `signed char` cast of the Uint8 cell */
  public getChildNumber(number: number): number {
    return (this.chunk(number).childNumberCells[number & GalerkinElementTable.CHUNK_MASK]! << 24) >> 24;
  }

  public setChildNumber(number: number, value: number): void {
    this.chunk(number).childNumberCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getNumberOfPatches(number: number): number {
    return this.chunk(number).numberOfPatchesCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setNumberOfPatches(number: number, value: number): void {
    this.chunk(number).numberOfPatchesCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getParent(number: number): number {
    return this.chunk(number).parentCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setParent(number: number, value: number): void {
    this.chunk(number).parentCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  public getFirstRegularChild(number: number): number {
    return this.chunk(number).firstRegularChildCells[number & GalerkinElementTable.CHUNK_MASK]!;
  }

  public setFirstRegularChild(number: number, value: number): void {
    this.chunk(number).firstRegularChildCells[number & GalerkinElementTable.CHUNK_MASK] = value;
  }

  private chunk(number: number): GalerkinElementTableChunk {
    return this.chunks[(number - this.firstNumber) >> GalerkinElementTable.CHUNK_BITS]!;
  }

  private clearRow(number: number): void {
    const rowChunk = this.chunk(number);
    const index = number & GalerkinElementTable.CHUNK_MASK;
    const first = this.getCoefficientOffset(number);
    const end = first + this.coefficientsPerElement * 3;
    rowChunk.radianceCells.fill(0.0, first, end);
    rowChunk.receivedRadianceCells.fill(0.0, first, end);
    const colorOffset = this.getColorOffset(number);
    rowChunk.edCells.fill(0.0, colorOffset, colorOffset + 3);
    rowChunk.rdCells.fill(0.0, colorOffset, colorOffset + 3);
    rowChunk.areaCells[index] = 0.0;
    rowChunk.minimumAreaCells[index] = 0.0;
    rowChunk.blockerSizeCells[index] = 0.0;
    rowChunk.potentialCells[index] = 0.0;
    rowChunk.receivedPotentialCells[index] = 0.0;
    rowChunk.unShotPotentialCells[index] = 0.0;
    rowChunk.directPotentialCells[index] = 0.0;
    rowChunk.flagsCells[index] = 0;
    rowChunk.basisSizeCells[index] = 0;
    rowChunk.basisUsedCells[index] = 0;
    rowChunk.childNumberCells[index] = 0;
    rowChunk.hasUnShotRadianceCells[index] = 0;
    rowChunk.numberOfPatchesCells[index] = 0;
    rowChunk.parentCells[index] = -1;
    rowChunk.firstRegularChildCells[index] = -1;
    rowChunk.handleCells[index] = null;
  }
}
