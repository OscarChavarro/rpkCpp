import type { Ray } from "../element/Ray.js";
import type { BinnedSahInstanceHierarchy } from "./BinnedSahInstanceHierarchy.js";
import type { BinnedSahInstanceVisitor } from "./BinnedSahInstanceVisitor.js";
import type { BinnedSahLeafVisitor } from "./BinnedSahLeafVisitor.js";

/** Leaf test of the inner hierarchy: takes the ray to object space (cpp:
a local of the traversal) */
export class _BinnedSahInstanceAdapter implements BinnedSahLeafVisitor {
    private owner: BinnedSahInstanceHierarchy | null;
    private worldRay: Ray | null;
    private visitor: BinnedSahInstanceVisitor | null;

    /** Reused through a `BinnedSahTraversalWorkspace`: see `set` */
    public constructor() {
        this.owner = null;
        this.worldRay = null;
        this.visitor = null;
    }

    public set(inOwner: BinnedSahInstanceHierarchy, inWorldRay: Ray, inVisitor: BinnedSahInstanceVisitor): void {
        this.owner = inOwner;
        this.worldRay = inWorldRay;
        this.visitor = inVisitor;
    }

    public visit(instance: number, inOutBestT: number[]): void {
        this.visitor!.visit(instance, this.owner!.toObjectSpace(instance, this.worldRay!), inOutBestT);
    }
}
