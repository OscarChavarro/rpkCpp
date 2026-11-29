import type { SharedLock } from "./SharedLock.js";

/**
A condition variable over one word of shared memory, tied to a `SharedLock`:
the counterpart, between JavaScript workers, of Java's `Condition`.

The word is a sequence number that every signal increments; a thread that
waits sleeps until the sequence changes (or the wait period ends), so a
signal given between its unlock and its sleep is not lost. As in Java,
`await` may return without a signal, and callers test their predicate in a
loop.
*/
export class SharedCondition {
    /**
    @param words shared words; the same memory in every worker
    @param index position of the sequence word
    @param lock the lock that protects the predicate of the condition
    @param waitMilliseconds longest period of one wait
    */
    public constructor(
        private readonly words: Int32Array,
        private readonly index: number,
        private readonly lock: SharedLock,
        private readonly waitMilliseconds: number,
    ) {}

    /** Called with the lock taken: releases it while waiting, and takes it again */
    public await(): void {
        const sequence: number = Atomics.load(this.words, this.index);
        this.lock.unlock();
        Atomics.wait(this.words, this.index, sequence, this.waitMilliseconds);
        this.lock.lock();
    }

    /** Wakes one waiting thread */
    public signal(): void {
        Atomics.add(this.words, this.index, 1);
        Atomics.notify(this.words, this.index, 1);
    }

    /** Wakes every waiting thread */
    public signalAll(): void {
        Atomics.add(this.words, this.index, 1);
        Atomics.notify(this.words, this.index);
    }

    /** Wakes every waiting thread without signaling (i.e. to make them see a failure) */
    public wakeAll(): void {
        Atomics.notify(this.words, this.index);
    }
}
