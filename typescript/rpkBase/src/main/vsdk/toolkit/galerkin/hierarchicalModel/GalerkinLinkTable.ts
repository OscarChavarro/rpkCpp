import type { ArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/ArrayAllocator";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { GalerkinElementTable } from "./GalerkinElementTable";
import { Interaction } from "./Interaction";

/**
The typed array columns of one chunk of rows of a GalerkinLinkTable, as a
plain object, to send to the attached tables of the parallel Jacobi workers
(see GalerkinElementTableColumns)
*/
export interface GalerkinLinkTableColumns {
  readonly receiverCells: Int32Array;
  readonly sourceCells: Int32Array;
  readonly coefficientCells: Float64Array;
  readonly deltaKCells: Float64Array;
  readonly visibilityCells: Uint8Array;
  readonly receiverBasisSizeCells: Uint8Array;
  readonly sourceBasisSizeCells: Uint8Array;
  readonly receiverCubatureSizeCells: Uint8Array;
}

/**
The columns of one chunk of rows of a GalerkinLinkTable, and the handles of
its rows (none in an attached table, whose handles are made on demand)
*/
class GalerkinLinkTableChunk {
  public readonly columns: GalerkinLinkTableColumns;
  public readonly receiverCells: Int32Array;
  public readonly sourceCells: Int32Array;
  public readonly coefficientCells: Float64Array;
  public readonly deltaKCells: Float64Array;
  public readonly visibilityCells: Uint8Array;
  public readonly receiverBasisSizeCells: Uint8Array;
  public readonly sourceBasisSizeCells: Uint8Array;
  public readonly receiverCubatureSizeCells: Uint8Array;
  public readonly links: Interaction[] | null;

  public constructor(
    columns: GalerkinLinkTableColumns,
    table: GalerkinLinkTable,
    firstRow: number,
    withHandles: boolean,
  ) {
    this.columns = columns;
    this.receiverCells = columns.receiverCells;
    this.sourceCells = columns.sourceCells;
    this.coefficientCells = columns.coefficientCells;
    this.deltaKCells = columns.deltaKCells;
    this.visibilityCells = columns.visibilityCells;
    this.receiverBasisSizeCells = columns.receiverBasisSizeCells;
    this.sourceBasisSizeCells = columns.sourceBasisSizeCells;
    this.receiverCubatureSizeCells = columns.receiverCubatureSizeCells;
    if (!withHandles) {
      this.links = null;
      return;
    }
    const size = GalerkinLinkTable.CHUNK_SIZE;
    this.links = new Array<Interaction>(size);
    for (let i = 0; i < size; i++) {
      const link = new Interaction();
      link.attach(table, firstRow + i);
      this.links[i] = link;
    }
  }

  public static allocateColumns(allocator: ArrayAllocator, coefficientsPerLink: number): GalerkinLinkTableColumns {
    const size = GalerkinLinkTable.CHUNK_SIZE;
    return {
      receiverCells: allocator.allocateInt32(size),
      sourceCells: allocator.allocateInt32(size),
      coefficientCells: allocator.allocateFloat64(size * coefficientsPerLink),
      deltaKCells: allocator.allocateFloat64(size),
      visibilityCells: allocator.allocateUint8(size),
      receiverBasisSizeCells: allocator.allocateUint8(size),
      sourceBasisSizeCells: allocator.allocateUint8(size),
      receiverCubatureSizeCells: allocator.allocateUint8(size),
    };
  }
}

/**
The links (interactions) of a Galerkin solve as a flat table: one row per
link, the columns being the receiver and source element numbers (see
GalerkinElementTable), the coupling coefficients (a fixed number per row,
the square of the basis size of the solve), the error estimate `deltaK`, the
visibility and the basis and cubature counts. This is the link layout of
`doc/gpuPlanResidentSolver.md`, as the CPU data structure (step 11 of
`doc/typeScriptSharedMemoryAllocationPlan.md`); the columns are allocated
through an ArrayAllocator, so that they can be placed in shared memory
(`SharedArrayAllocator` over a `SharedRegion`) instead of the heap.

An Interaction is the handle of one row: the table keeps one handle per row,
so an Interaction stays valid as long as its row is allocated, and the code
that keeps links in lists or passes them to functions is unchanged.

Rows live in chunks that never move, so the handles, the columns of existing
rows and the coefficient views stay valid while other rows are allocated. A
row given by `allocate` is cleared; the row released last is given first.

TypeScript adaptation: `allocate` and `release` take no lock (the C++ ones
do): only the thread that owns the table allocates in it. In parallel Jacobi
(step 11.2) the owner's table lives in a SharedRegion, and only the main
thread allocates the rows of the new links, while committing the records in
serial order; the workers have attached tables (no allocator, attachChunk)
over the same chunks, whose handles are made on demand (getLink), so that a
worker holds no handle per link; their work links (refineSubInteraction) are
rows of a scratch table of their own.

The receiver and source columns are Int32 (-1 for no element); the
visibility and the counts are Uint8 columns, so they hold 0..255 as the C++
`unsigned char` getters return them.
*/
export class GalerkinLinkTable {
  public static readonly CHUNK_BITS = 14;
  public static readonly CHUNK_SIZE = 1 << GalerkinLinkTable.CHUNK_BITS;
  public static readonly CHUNK_MASK = GalerkinLinkTable.CHUNK_SIZE - 1;
  public static readonly MAXIMUM_CHUNKS = 1 << 17;

  private readonly coefficientsPerLink: number;
  private readonly elements: GalerkinElementTable;
  private readonly allocator: ArrayAllocator | null;
  private readonly chunks: GalerkinLinkTableChunk[] = [];
  private rowCount = 0;
  private readonly freeRows: number[] = [];

  public constructor(
    inCoefficientsPerLink: number,
    inElements: GalerkinElementTable,
    inAllocator: ArrayAllocator | null,
  ) {
    this.coefficientsPerLink = inCoefficientsPerLink;
    this.elements = inElements;
    this.allocator = inAllocator;
  }

  /** @return the handle of a new cleared row */
  public allocate(): Interaction {
    let row: number;
    if (this.freeRows.length > 0) {
      row = this.freeRows.pop()!;
    }
    else {
      row = this.rowCount;
      const chunkIndex = row >> GalerkinLinkTable.CHUNK_BITS;
      if (chunkIndex >= GalerkinLinkTable.MAXIMUM_CHUNKS) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "GalerkinLinkTable::allocate", "Too many Galerkin links");
      }
      if (chunkIndex >= this.chunks.length) {
        this.chunks.push(new GalerkinLinkTableChunk(
          GalerkinLinkTableChunk.allocateColumns(this.allocator!, this.coefficientsPerLink),
          this, chunkIndex << GalerkinLinkTable.CHUNK_BITS, true));
      }
      this.rowCount++;
    }
    this.clearRow(row);
    return this.getLink(row);
  }

  /** Gives back the row of the handle */
  public release(link: Interaction): void {
    this.freeRows.push(link.getRow());
  }

  /** @return the handle of an allocated row */
  public getLink(row: number): Interaction {
    const links = this.chunk(row).links;
    if (links === null) {
      // An attached table: a handle made for the caller
      const link = new Interaction();
      link.attach(this, row);
      return link;
    }
    return links[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public getNumberOfChunks(): number {
    return this.chunks.length;
  }

  /** The typed array columns of the chunk, to send to an attached table */
  public getChunkColumns(chunkIndex: number): GalerkinLinkTableColumns {
    return this.chunks[chunkIndex]!.columns;
  }

  /** An attached table (no allocator) takes the next chunk of the owner's table */
  public attachChunk(chunkIndex: number, columns: GalerkinLinkTableColumns): void {
    if (chunkIndex !== this.chunks.length) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "GalerkinLinkTable::attachChunk", "Chunks attached out of order");
    }
    this.chunks.push(new GalerkinLinkTableChunk(columns, this, chunkIndex << GalerkinLinkTable.CHUNK_BITS, false));
  }

  /** @return the number of coefficients of every row */
  public getCoefficientsPerLink(): number {
    return this.coefficientsPerLink;
  }

  public getElements(): GalerkinElementTable {
    return this.elements;
  }

  public getReceiver(row: number): number {
    return this.chunk(row).receiverCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setReceiver(row: number, element: number): void {
    this.chunk(row).receiverCells[row & GalerkinLinkTable.CHUNK_MASK] = element;
  }

  public getSource(row: number): number {
    return this.chunk(row).sourceCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setSource(row: number, element: number): void {
    this.chunk(row).sourceCells[row & GalerkinLinkTable.CHUNK_MASK] = element;
  }

  /**
  The coefficients of the row: a view of getCoefficientsPerLink cells of the
  coefficient column of its chunk (TypeScript: a new view per call; the
  handles keep theirs, see Interaction.getK)
  */
  public getCoefficients(row: number): Float64Array {
    const first = (row & GalerkinLinkTable.CHUNK_MASK) * this.coefficientsPerLink;
    return this.chunk(row).coefficientCells.subarray(first, first + this.coefficientsPerLink);
  }

  public getDeltaK(row: number): number {
    return this.chunk(row).deltaKCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setDeltaK(row: number, value: number): void {
    this.chunk(row).deltaKCells[row & GalerkinLinkTable.CHUNK_MASK] = value;
  }

  public getVisibility(row: number): number {
    return this.chunk(row).visibilityCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setVisibility(row: number, value: number): void {
    this.chunk(row).visibilityCells[row & GalerkinLinkTable.CHUNK_MASK] = value;
  }

  public getReceiverBasisSize(row: number): number {
    return this.chunk(row).receiverBasisSizeCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setReceiverBasisSize(row: number, value: number): void {
    this.chunk(row).receiverBasisSizeCells[row & GalerkinLinkTable.CHUNK_MASK] = value;
  }

  public getSourceBasisSize(row: number): number {
    return this.chunk(row).sourceBasisSizeCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setSourceBasisSize(row: number, value: number): void {
    this.chunk(row).sourceBasisSizeCells[row & GalerkinLinkTable.CHUNK_MASK] = value;
  }

  public getReceiverCubatureSize(row: number): number {
    return this.chunk(row).receiverCubatureSizeCells[row & GalerkinLinkTable.CHUNK_MASK]!;
  }

  public setReceiverCubatureSize(row: number, value: number): void {
    this.chunk(row).receiverCubatureSizeCells[row & GalerkinLinkTable.CHUNK_MASK] = value;
  }

  private chunk(row: number): GalerkinLinkTableChunk {
    return this.chunks[row >> GalerkinLinkTable.CHUNK_BITS]!;
  }

  private clearRow(row: number): void {
    const rowChunk = this.chunk(row);
    const index = row & GalerkinLinkTable.CHUNK_MASK;
    rowChunk.receiverCells[index] = -1;
    rowChunk.sourceCells[index] = -1;
    const first = index * this.coefficientsPerLink;
    rowChunk.coefficientCells.fill(0.0, first, first + this.coefficientsPerLink);
    rowChunk.deltaKCells[index] = 0.0;
    rowChunk.visibilityCells[index] = 0;
    rowChunk.receiverBasisSizeCells[index] = 0;
    rowChunk.sourceBasisSizeCells[index] = 0;
    rowChunk.receiverCubatureSizeCells[index] = 0;
  }
}
