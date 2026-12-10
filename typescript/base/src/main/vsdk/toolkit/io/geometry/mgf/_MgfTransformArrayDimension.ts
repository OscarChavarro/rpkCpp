/**
One dimension "-a n" of an "xf" array: its size and the counter that runs
from 0 to n - 1, with the text the counter is given to the transform and to
the instance name.

TypeScript port note: counter and size are Java shorts; the increment of
the counter wraps as Java's does.
*/
export class _MgfTransformArrayDimension {
    private counter: number;
    private size: number;
    private counterText: string;

    public constructor() {
        this.counter = 0;
        this.size = 0;
        this.counterText = "0";
    }

    // Starts the counter at 0
    public start(inSize: number): void {
        this.counterText = "0";
        this.counter = 0;
        this.size = inSize;
    }

    // Increments the counter; false when it reached the size
    public advance(): boolean {
        this.counter = ((this.counter + 1) << 16) >> 16;
        return this.counter < this.size;
    }

    // Back to 0, text included
    public restart(): void {
        this.counterText = "0";
        this.counter = 0;
    }

    // Writes the counter into its text
    public updateCounterText(): void {
        this.counterText = String(this.counter);
    }

    public getCounterText(): string {
        return this.counterText;
    }
}
