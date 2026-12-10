import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { IllegalStateException } from "../lang/IllegalStateException.js";
import { IndexOutOfBoundsException } from "../lang/IndexOutOfBoundsException.js";
import { NullPointerException } from "../lang/NullPointerException.js";
import { ConcurrentModificationException } from "./ConcurrentModificationException.js";
import { NoSuchElementException } from "./NoSuchElementException.js";
import { type Comparator } from "./Comparator.js";
import { type Iterator } from "./Iterator.js";
import { Objects } from "./Objects.js";
import { TimSort } from "./TimSort.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";

/** Array-backed Java List with index checks and fail-fast iterators. */
export class ArrayList<T> implements Iterable<T> {
    private readonly elements: T[];
    private modificationCount = 0;

    public constructor(initialCapacityOrValues: number | Iterable<T> = 10) {
        if (typeof initialCapacityOrValues === "number") {
            if (!Number.isInteger(initialCapacityOrValues) || initialCapacityOrValues < 0)
                throw new IllegalArgumentException("Illegal Capacity: " + initialCapacityOrValues);
            this.elements = [];
        } else this.elements = Array.from(initialCapacityOrValues);
    }

    public size(): number {
        return this.elements.length;
    }
    public isEmpty(): boolean {
        return this.elements.length === 0;
    }
    public contains(value: T): boolean {
        return this.indexOf(value) >= 0;
    }
    public get(index: number): T {
        this.requireElementIndex(index);
        return this.elements[index] as T;
    }
    public set(index: number, value: T): T {
        this.requireElementIndex(index);
        const previous = this.elements[index] as T;
        this.elements[index] = value;
        return previous;
    }

    public add(value: T): boolean;
    public add(index: number, value: T): void;
    public add(indexOrValue: number | T, value?: T): boolean | void {
        if (arguments.length === 2) {
            const index = indexOrValue as number;
            this.requirePositionIndex(index);
            this.elements.splice(index, 0, value as T);
            this.modificationCount++;
            return;
        }
        this.elements.push(indexOrValue as T);
        this.modificationCount++;
        return true;
    }

    public addAll(values: Iterable<T>): boolean;
    public addAll(index: number, values: Iterable<T>): boolean;
    public addAll(indexOrValues: number | Iterable<T>, values?: Iterable<T>): boolean {
        const index = typeof indexOrValues === "number" ? indexOrValues : this.size();
        const source = typeof indexOrValues === "number" ? values : indexOrValues;
        this.requirePositionIndex(index);
        // Java's `c.toArray()` on a null collection
        if (source === undefined || source === null) throw new NullPointerException();
        // A copy first, so that list.addAll(list) appends a copy of the list
        const additions = Array.from(source);
        if (additions.length === 0) return false;
        // Element by element, not as arguments of splice, whose count the
        // engine limits (about 10^5)
        const tail = index === this.elements.length ? [] : this.elements.splice(index);
        for (let i = 0; i < additions.length; i++) this.elements.push(additions[i] as T);
        for (let i = 0; i < tail.length; i++) this.elements.push(tail[i] as T);
        this.modificationCount++;
        return true;
    }

    /** Java remove(int). Use removeElement for an element when T may be number. */
    public remove(index: number): T {
        return this.removeAt(index);
    }
    public removeAt(index: number): T {
        this.requireElementIndex(index);
        const removed = this.elements.splice(index, 1)[0] as T;
        this.modificationCount++;
        return removed;
    }
    public removeElement(value: T): boolean {
        const index = this.indexOf(value);
        if (index < 0) return false;
        this.removeAt(index);
        return true;
    }
    public clear(): void {
        if (this.elements.length > 0) {
            this.elements.length = 0;
            this.modificationCount++;
        }
    }
    public indexOf(value: T): number {
        for (let i = 0; i < this.elements.length; i++) if (Objects.equals(this.elements[i] as T, value)) return i;
        return -1;
    }
    public lastIndexOf(value: T): number {
        for (let i = this.elements.length - 1; i >= 0; i--) if (Objects.equals(this.elements[i] as T, value)) return i;
        return -1;
    }
    /**
    `ArrayList.ensureCapacity(int)`: the engine grows its arrays by itself,
    so there is nothing to reserve.
    */
    public ensureCapacity(_minCapacity: number): void {}
    /**
    `List.sort(Comparator)`: a stable sort with Java's TimSort comparison
    sequence, by the natural order of the elements when the comparator is
    null.
    */
    public sort(c: Comparator<T> | null): void {
        const comparator = c ?? new _NaturalOrderComparator<T>();
        TimSort.sort(this.elements, 0, this.elements.length, (left: T, right: T) => comparator.compare(left, right));
        this.modificationCount++;
    }
    public toArray(): T[] {
        return this.elements.slice();
    }

    public iterator(): Iterator<T> {
        const list = this;
        let cursor = 0;
        let lastReturned = -1;
        let expectedModificationCount = this.modificationCount;
        // JDK 17 ArrayList.Itr: hasNext() compares the cursor with the size
        // only; next() and remove() check for comodification first.
        const check = (): void => {
            if (list.modificationCount !== expectedModificationCount) throw new ConcurrentModificationException();
        };
        return {
            hasNext: (): boolean => {
                return cursor !== list.size();
            },
            next: (): T => {
                check();
                if (cursor >= list.size()) throw new NoSuchElementException();
                lastReturned = cursor;
                cursor++;
                return list.get(lastReturned);
            },
            remove: (): void => {
                if (lastReturned < 0) throw new IllegalStateException();
                check();
                list.removeAt(lastReturned);
                cursor = lastReturned;
                lastReturned = -1;
                expectedModificationCount = list.modificationCount;
            },
        };
    }

    public *[Symbol.iterator](): IterableIterator<T> {
        const iterator = this.iterator();
        while (iterator.hasNext()) yield iterator.next();
    }

    /** JDK 17 `Objects.checkIndex`, used by get, set and remove(int). */
    private requireElementIndex(index: number): void {
        if (!Number.isInteger(index) || index < 0 || index >= this.elements.length)
            throw new IndexOutOfBoundsException(`Index ${index} out of bounds for length ${this.elements.length}`);
    }
    /** JDK 17 `ArrayList.rangeCheckForAdd`, used by add(int, E) and addAll(int, c). */
    private requirePositionIndex(index: number): void {
        if (!Number.isInteger(index) || index < 0 || index > this.elements.length)
            throw new IndexOutOfBoundsException(`Index: ${index}, Size: ${this.elements.length}`);
    }
}
