/**
An integer in one word of shared memory, with atomic operations: the
counterpart, between JavaScript workers, of Java's `AtomicInteger`. It is the
usual way to hand out work (the next tile, the next item) to workers that
take it themselves.
*/
export class SharedCounter {
    /**
    @param words shared words; the same memory in every worker
    @param index position of the word of the counter
    */
    public constructor(
        private readonly words: Int32Array,
        private readonly index: number,
    ) {}

    public get(): number {
        return Atomics.load(this.words, this.index);
    }

    public set(value: number): void {
        Atomics.store(this.words, this.index, value);
    }

    /** @return the value before adding */
    public getAndAdd(delta: number): number {
        return Atomics.add(this.words, this.index, delta);
    }

    /** @return the value after adding one */
    public incrementAndGet(): number {
        return Atomics.add(this.words, this.index, 1) + 1;
    }

    /** @return the value after subtracting one */
    public decrementAndGet(): number {
        return Atomics.sub(this.words, this.index, 1) - 1;
    }

    /** @return true when the value was `expected` and is now `value` */
    public compareAndSet(expected: number, value: number): boolean {
        return Atomics.compareExchange(this.words, this.index, expected, value) === expected;
    }
}
