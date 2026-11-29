/**
A mutual exclusion lock over one word of shared memory, usable by every
worker that holds a view of that memory: the counterpart, between JavaScript
workers, of Java's `ReentrantLock` without reentrance (a thread that locks it
twice waits for itself).

The word is 0 when the lock is free and 1 when it is taken. Waiting blocks the
thread with `Atomics.wait`, so it must not be used on a browser main thread
(see `SharedMemorySupport`).
*/
export class SharedLock {
    /** Default period, in milliseconds, after which a waiting thread checks again */
    public static readonly DEFAULT_WAIT_MILLISECONDS = 1000;

    /**
    @param words shared words; the same view (or another view of the same
    memory) in every worker
    @param index position of the word of the lock
    @param waitMilliseconds period after which a waiting thread checks again
    */
    public constructor(
        private readonly words: Int32Array,
        private readonly index: number,
        private readonly waitMilliseconds: number = SharedLock.DEFAULT_WAIT_MILLISECONDS,
    ) {}

    /** Waits until the lock is free and takes it */
    public lock(): void {
        while (Atomics.compareExchange(this.words, this.index, 0, 1) !== 0) {
            Atomics.wait(this.words, this.index, 1, this.waitMilliseconds);
        }
    }

    /** @return true when the lock was free and is now taken by this thread */
    public tryLock(): boolean {
        return Atomics.compareExchange(this.words, this.index, 0, 1) === 0;
    }

    /** Frees the lock and wakes one waiting thread */
    public unlock(): void {
        Atomics.store(this.words, this.index, 0);
        Atomics.notify(this.words, this.index, 1);
    }

    /** Wakes every waiting thread without changing the lock (i.e. to make them see a failure) */
    public wakeAll(): void {
        Atomics.notify(this.words, this.index);
    }
}
