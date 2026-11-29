/**
A reusable barrier over two words of shared memory (an arrival count and a
generation number): the counterpart, between JavaScript workers, of Java's
`CyclicBarrier`, with its barrier action run by the last thread to arrive
while the others wait.

A failure word can be given: when it becomes non zero (a worker failed), the
threads waiting at the barrier stop waiting and `arrive` answers false, so no
thread waits forever for one that will never arrive.
*/
export class SharedBarrier {
    /**
    @param words shared words; the same memory in every worker
    @param countIndex position of the arrival count
    @param generationIndex position of the generation number
    @param parties number of threads that arrive at the barrier
    @param waitMilliseconds period after which a waiting thread checks the
    failure word again
    @param failureIndex position of the failure word, or -1 for none
    */
    public constructor(
        private readonly words: Int32Array,
        private readonly countIndex: number,
        private readonly generationIndex: number,
        private readonly parties: number,
        private readonly waitMilliseconds: number,
        private readonly failureIndex: number = -1,
    ) {}

    /** @return number of threads that arrive at the barrier */
    public getParties(): number {
        return this.parties;
    }

    /**
    Waits until all the parties arrive. The last one to arrive runs
    `lastAction` (while all the others wait) before letting them go on.
    @param lastAction barrier action, or null
    @return false when the wait ended because of a failure
    */
    public arrive(lastAction: (() => void) | null): boolean {
        const words: Int32Array = this.words;
        const generation: number = Atomics.load(words, this.generationIndex);
        if (Atomics.add(words, this.countIndex, 1) === this.parties - 1) {
            Atomics.store(words, this.countIndex, 0);
            if (lastAction !== null) {
                lastAction();
            }
            Atomics.add(words, this.generationIndex, 1);
            Atomics.notify(words, this.generationIndex);
            return true;
        }
        while (Atomics.load(words, this.generationIndex) === generation) {
            if (this.hasFailed()) {
                return false;
            }
            Atomics.wait(words, this.generationIndex, generation, this.waitMilliseconds);
        }
        return true;
    }

    /** @return true when the failure word is set */
    public hasFailed(): boolean {
        return this.failureIndex >= 0 && Atomics.load(this.words, this.failureIndex) !== 0;
    }

    /** Wakes every waiting thread without releasing the barrier (i.e. to make them see a failure) */
    public wakeAll(): void {
        Atomics.notify(this.words, this.generationIndex);
    }
}
