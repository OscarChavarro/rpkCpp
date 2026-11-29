import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import type { ArrayAllocator } from "./ArrayAllocator.js";

/** Element type of a column of a `SharedTable` */
export type SharedColumnType = "f64" | "f32" | "i32" | "u8";

/** The typed array of a column */
export type SharedColumn = Float64Array | Float32Array | Int32Array | Uint8Array;

/**
One field of the records of a `SharedTable`: its name, element type and
arity (elements per row: 1 for a scalar, 3 for a `Vector3Dd`, 16 for a
`Matrix4x4d`).
*/
export interface SharedColumnSpecification {
    readonly name: string;
    readonly type: SharedColumnType;
    readonly arity?: number;
}

/**
What a `SharedTable` gives a worker so it can read and write the same rows:
the schema, the header words and the columns (typed arrays over the shared
memory of the owner, shared, not copied, by the structured clone of a
message).
*/
export interface SharedTableDescriptor {
    readonly columns: readonly SharedColumnSpecification[];
    readonly header: Int32Array;
    readonly data: readonly SharedColumn[];
    readonly nextFree: Int32Array;
}

/** Words of the header of a `SharedTable` */
export const SharedTableHeader = {
    /** Rows handed out so far: the rows below it are allocated or free */
    ROW_COUNT: 0,
    /** Rows the columns have room for */
    CAPACITY: 1,
    /** First free row (-1: none), the free rows linked through `nextFree` */
    FREE_HEAD: 2,
    /** Grows each time `expand` replaces the columns */
    LAYOUT_VERSION: 3,
    WORDS: 4,
} as const;

/**
Records stored as columns (struct of arrays), the allocator of rows for
`Entity` data that is a large graph of small objects (main step 9 of the
shared memory plan of RenderPark). With a `SharedArrayAllocator` the columns
are in shared memory and every worker that attaches the table reads and
writes the same rows; with the heap allocator (no shared memory) it is an
ordinary table, the fallback.

It has no Java counterpart (Java threads share one heap): code keeps its
objects there and uses tables only where this port has to share them.

The schema is a list of columns of scalar types; conventions for the rest:
  - a fixed arity vector is one column of that arity (a `Vector3Dd` is an
    `f64` column of arity 3);
  - a reference is the row of the referenced record in an `i32` column, -1
    for null; a polymorphic reference adds a kind column whose values come
    from a `SharedKindRegistry`;
  - a variable length list is a (first, count) pair of `i32` columns over the
    rows of another table holding the elements;
  - a string is the id of a `SharedStringTable`.
Hot loops read the columns directly (`getFloat64Column` and similar); the
API and the cold paths use handles (see `SharedTableHandles`).

Rows are allocated as `MemoryPool` does (`allocate`, `free`, `clear`,
`expand`) by the owner, the one thread that allocates, while no worker reads
the table. The order is deterministic: a freed row is reused before the
table grows, the last freed first, so the rows of a computation do not
depend on the timing of the threads. Workers that produce records in
parallel stage them and the owner commits them in serial order
(`allocateRows`). An allocated row comes filled with zeros.

Workers attach the table (`attach(describe())`): they read and write cells
(each cell written by one thread in a phase) and can not allocate. When the
owner expands it, the columns are replaced; `isCurrent` then tells a worker
to attach the new descriptor.
*/
export class SharedTable {
    private readonly columnSpecifications: readonly SharedColumnSpecification[];
    private readonly columnIndexes: Map<string, number> = new Map<string, number>();
    private readonly header: Int32Array;
    private data: SharedColumn[];
    private nextFree: Int32Array;
    private readonly allocator: ArrayAllocator | null;
    private layoutVersion: number;

    /**
    @param columns schema of the records (unique names, arity from 1)
    @param allocator where the header and the columns go (a
    `SharedArrayAllocator` to share the table)
    @param initialCapacity rows the columns have room for at first
    */
    public constructor(
        columns: readonly SharedColumnSpecification[],
        allocator: ArrayAllocator,
        initialCapacity?: number,
    );
    /** Attaches the columns of another table: see `attach` */
    public constructor(descriptor: SharedTableDescriptor);
    public constructor(
        first: readonly SharedColumnSpecification[] | SharedTableDescriptor,
        allocator: ArrayAllocator | null = null,
        initialCapacity: number = 16,
    ) {
        if (Array.isArray(first)) {
            const columns = first as readonly SharedColumnSpecification[];
            SharedTable.checkSchema(columns);
            if (!Number.isInteger(initialCapacity) || initialCapacity < 1) {
                throw new IllegalArgumentException("The initial capacity must be a positive integer");
            }
            this.columnSpecifications = columns.map((c) => ({ name: c.name, type: c.type, arity: c.arity ?? 1 }));
            this.allocator = allocator;
            this.header = allocator!.allocateInt32(SharedTableHeader.WORDS);
            this.header[SharedTableHeader.FREE_HEAD] = -1;
            this.header[SharedTableHeader.CAPACITY] = initialCapacity;
            this.data = this.columnSpecifications.map((c) => this.allocateColumn(c, initialCapacity));
            this.nextFree = allocator!.allocateInt32(initialCapacity);
        } else {
            const descriptor = first as SharedTableDescriptor;
            this.columnSpecifications = descriptor.columns;
            this.allocator = null;
            this.header = descriptor.header;
            this.data = [...descriptor.data];
            this.nextFree = descriptor.nextFree;
        }
        this.layoutVersion = this.header[SharedTableHeader.LAYOUT_VERSION]!;
        this.columnSpecifications.forEach((c, i) => this.columnIndexes.set(c.name, i));
    }

    /**
    A table over the columns of the table that described them (in a worker):
    it reads and writes the same rows and can not allocate.
    @param descriptor what `describe` of the owner gave
    */
    public static attach(descriptor: SharedTableDescriptor): SharedTable {
        return new SharedTable(descriptor);
    }

    /** @return what a worker needs to `attach` this table */
    public describe(): SharedTableDescriptor {
        return {
            columns: this.columnSpecifications,
            header: this.header,
            data: [...this.data],
            nextFree: this.nextFree,
        };
    }

    /** @return true when this table can allocate (it is not attached) */
    public isOwner(): boolean {
        return this.allocator !== null;
    }

    /**
    @return false when the owner replaced the columns (`expand`) after this
    table was attached: attach its new descriptor
    */
    public isCurrent(): boolean {
        return this.header[SharedTableHeader.LAYOUT_VERSION] === this.layoutVersion;
    }

    public getColumnSpecifications(): readonly SharedColumnSpecification[] {
        return this.columnSpecifications;
    }

    /** @return the position of the column in the schema, or -1 */
    public getColumnIndex(name: string): number {
        return this.columnIndexes.get(name) ?? -1;
    }

    /** @return elements per row of the column */
    public getArity(name: string): number {
        return this.columnSpecifications[this.indexOf(name)]!.arity!;
    }

    /** @return the typed array of the column: row r starts at r times its arity */
    public getColumn(name: string): SharedColumn {
        return this.data[this.indexOf(name)]!;
    }

    public getFloat64Column(name: string): Float64Array {
        return this.typedColumn(name, "f64") as Float64Array;
    }

    public getFloat32Column(name: string): Float32Array {
        return this.typedColumn(name, "f32") as Float32Array;
    }

    public getInt32Column(name: string): Int32Array {
        return this.typedColumn(name, "i32") as Int32Array;
    }

    public getUint8Column(name: string): Uint8Array {
        return this.typedColumn(name, "u8") as Uint8Array;
    }

    /** @return rows handed out so far (allocated or freed later): the rows to scan */
    public getRowCount(): number {
        return this.header[SharedTableHeader.ROW_COUNT]!;
    }

    public getCapacity(): number {
        return this.header[SharedTableHeader.CAPACITY]!;
    }

    /**
    @return a row filled with zeros: the last freed row, or a new one at the
    end (the columns grow when full)
    */
    public allocate(): number {
        this.checkOwner();
        const free: number = this.header[SharedTableHeader.FREE_HEAD]!;
        if (free >= 0) {
            this.header[SharedTableHeader.FREE_HEAD] = this.nextFree[free]!;
            this.nextFree[free] = 0;
            this.zeroRows(free, 1);
            return free;
        }
        return this.allocateRows(1);
    }

    /**
    New rows at the end, in order (not from the free rows), as the serial
    commit of records staged by workers needs them.
    @param count rows to add
    @return the first of them
    */
    public allocateRows(count: number): number {
        this.checkOwner();
        if (!Number.isInteger(count) || count < 0) {
            throw new IllegalArgumentException("The number of rows must be a non negative integer");
        }
        const first: number = this.getRowCount();
        if (first + count > this.getCapacity()) {
            this.expand(Math.max(first + count, 2 * this.getCapacity()) - first);
        }
        this.header[SharedTableHeader.ROW_COUNT] = first + count;
        return first;
    }

    /**
    Makes a row available to the next `allocate`. The caller must not use it
    afterwards (nothing checks a row freed twice).
    */
    public free(row: number): void {
        this.checkOwner();
        this.checkRow(row);
        this.nextFree[row] = this.header[SharedTableHeader.FREE_HEAD]!;
        this.header[SharedTableHeader.FREE_HEAD] = row;
    }

    /** Frees every row at once (the columns keep their capacity) */
    public clear(): void {
        this.checkOwner();
        this.zeroRows(0, this.getRowCount());
        this.nextFree.fill(0, 0, this.getRowCount());
        this.header[SharedTableHeader.ROW_COUNT] = 0;
        this.header[SharedTableHeader.FREE_HEAD] = -1;
    }

    /**
    Makes room for more rows: the columns are replaced by larger ones of the
    allocator, with the same content (attached tables stop being current).
    @param numberOfElements rows to add room for, beyond the rows handed out
    @return true (as `MemoryPool.expand`)
    */
    public expand(numberOfElements: number): boolean {
        this.checkOwner();
        if (!Number.isInteger(numberOfElements) || numberOfElements < 0) {
            throw new IllegalArgumentException("The number of rows must be a non negative integer");
        }
        const capacity: number = this.getRowCount() + numberOfElements;
        if (capacity <= this.getCapacity()) {
            return true;
        }
        this.data = this.columnSpecifications.map((c, i) => {
            const column: SharedColumn = this.allocateColumn(c, capacity);
            column.set(this.data[i]! as never);
            return column;
        });
        const nextFree: Int32Array = this.allocator!.allocateInt32(capacity);
        nextFree.set(this.nextFree);
        this.nextFree = nextFree;
        this.header[SharedTableHeader.CAPACITY] = capacity;
        this.layoutVersion = this.header[SharedTableHeader.LAYOUT_VERSION]! + 1;
        this.header[SharedTableHeader.LAYOUT_VERSION] = this.layoutVersion;
        return true;
    }

    private allocateColumn(column: SharedColumnSpecification, rows: number): SharedColumn {
        const length: number = rows * (column.arity ?? 1);
        switch (column.type) {
            case "f64":
                return this.allocator!.allocateFloat64(length);
            case "f32":
                return this.allocator!.allocateFloat32(length);
            case "i32":
                return this.allocator!.allocateInt32(length);
            case "u8":
                return this.allocator!.allocateUint8(length);
        }
    }

    private zeroRows(first: number, count: number): void {
        this.columnSpecifications.forEach((c, i) => {
            this.data[i]!.fill(0, first * c.arity!, (first + count) * c.arity!);
        });
    }

    private indexOf(name: string): number {
        const index: number = this.getColumnIndex(name);
        if (index < 0) {
            throw new IllegalArgumentException("No column " + name + " in the table");
        }
        return index;
    }

    private typedColumn(name: string, type: SharedColumnType): SharedColumn {
        const index: number = this.indexOf(name);
        if (this.columnSpecifications[index]!.type !== type) {
            throw new IllegalArgumentException(
                "The column " + name + " is " + this.columnSpecifications[index]!.type + ", not " + type,
            );
        }
        return this.data[index]!;
    }

    private checkOwner(): void {
        if (this.allocator === null) {
            throw new IllegalStateException("An attached table can not allocate rows");
        }
    }

    private checkRow(row: number): void {
        if (!Number.isInteger(row) || row < 0 || row >= this.getRowCount()) {
            throw new IllegalArgumentException("Row " + row + " is not in the table");
        }
    }

    private static checkSchema(columns: readonly SharedColumnSpecification[]): void {
        const names: Set<string> = new Set<string>();
        for (const column of columns) {
            const arity: number = column.arity ?? 1;
            if (!Number.isInteger(arity) || arity < 1) {
                throw new IllegalArgumentException("The arity of column " + column.name + " must be from 1");
            }
            if (names.has(column.name)) {
                throw new IllegalArgumentException("Column " + column.name + " appears twice");
            }
            if (!["f64", "f32", "i32", "u8"].includes(column.type)) {
                throw new IllegalArgumentException("Column " + column.name + " has an unknown type");
            }
            names.add(column.name);
        }
    }
}
