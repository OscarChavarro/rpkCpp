import type { _MgfTransformContext } from "./_MgfTransformContext.js";

/**
The stack of open "xf" transforms: the current one is the innermost, each
context keeps its arguments and its array, and previous links the enclosing
ones.
*/
export class _MgfTransformStack {
    private current: _MgfTransformContext | null;

    public constructor() {
        this.current = null;
    }

    // The innermost open transform, or null when there is none
    public getCurrent(): _MgfTransformContext | null {
        return this.current;
    }

    public push(transform: _MgfTransformContext): void {
        transform.setPrevious(this.current);
        this.current = transform;
    }

    // Removes the innermost transform
    public pop(): void {
        const popped = this.current!;
        this.current = popped.getPrevious();
    }

    // Cumulative argument count of a context and the enclosing ones
    public static argumentCountFor(transform: _MgfTransformContext | null): number {
        return transform === null ? 0 : transform.getArgumentCount();
    }
}
