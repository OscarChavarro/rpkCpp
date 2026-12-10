import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { _MgfTransform } from "./_MgfTransform.js";
import type { _MgfTransformArray } from "./_MgfTransformArray.js";

/**
An open "xf" entity: its arguments, its arrays and the cumulative
transform of it and the enclosing ones
*/
export class _MgfTransformContext {
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    private readonly arguments: ArrayList<string>;
    private readonly array: _MgfTransformArray | null;
    private readonly argumentCount: number; // Arguments of this context and the enclosing ones
    private transform: _MgfTransform; // Cumulative transformation
    private reversed: boolean; // The transform mirrors: faces are reversed
    private id: number; // Unique transform id
    private previous: _MgfTransformContext | null; // Enclosing transformation context

    // @param inArray null when the entity has no arrays
    public constructor(inArguments: ArrayList<string>, inArray: _MgfTransformArray | null, inArgumentCount: number) {
        this.arguments = new ArrayList<string>(inArguments);
        this.array = inArray;
        this.argumentCount = inArgumentCount;
        this.transform = new _MgfTransform();
        this.reversed = false;
        this.id = 0;
        this.previous = null;
    }

    public getArguments(): ArrayList<string> {
        return this.arguments;
    }

    public getArray(): _MgfTransformArray | null {
        return this.array;
    }

    public getArgumentCount(): number {
        return this.argumentCount;
    }

    public getTransform(): _MgfTransform {
        return this.transform;
    }

    public isReversed(): boolean {
        return this.reversed;
    }

    public getId(): number {
        return this.id;
    }

    public setTransform(inTransform: _MgfTransform, inReversed: boolean, inId: number): void {
        this.transform = new _MgfTransform(inTransform);
        this.reversed = inReversed;
        this.id = inId;
    }

    public getPrevious(): _MgfTransformContext | null {
        return this.previous;
    }

    public setPrevious(context: _MgfTransformContext | null): void {
        this.previous = context;
    }
}
