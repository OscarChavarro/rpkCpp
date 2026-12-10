import type { PersistenceElement } from "../../PersistenceElement.js";
import type { MgfIncludeResolver } from "./MgfIncludeResolver.js";
import { _MgfInput } from "./_MgfInput.js";

/**
The inputs being read: the scene and the files it includes, innermost
current. Each input gets an id of its own.
*/
export class _MgfInputStack {
    private current: _MgfInput | null;
    private lastInputId: number;
    private readonly includeResolver: MgfIncludeResolver | null;

    // @param inIncludeResolver opens the files of "i" entities (not owned); null when there is none
    public constructor(inIncludeResolver: MgfIncludeResolver | null) {
        this.current = null;
        this.lastInputId = 0;
        this.includeResolver = inIncludeResolver;
    }

    // The input being read, or null when there is none
    public getCurrent(): _MgfInput | null {
        return this.current;
    }

    public getIncludeResolver(): MgfIncludeResolver | null {
        return this.includeResolver;
    }

    // Reads the given input next, until it is popped
    public push(fileName: string, source: PersistenceElement, ownsSource: boolean): void {
        this.current = new _MgfInput(fileName, source, ownsSource, ++this.lastInputId, this.current);
    }

    // Closes the current input; the one that included it is read again
    public pop(): void {
        if (this.current === null) {
            return;
        }
        const closed = this.current;
        this.current = closed.getPrevious();
        closed.close();
    }
}
