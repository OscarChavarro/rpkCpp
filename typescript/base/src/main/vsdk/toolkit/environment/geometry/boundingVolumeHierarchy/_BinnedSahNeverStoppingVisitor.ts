import type { BinnedSahLeafVisitor } from "./BinnedSahLeafVisitor.js";
import type { BinnedSahStoppingLeafVisitor } from "./BinnedSahStoppingLeafVisitor.js";

/**
Adapts a closest hit visitor, which never stops, to the traversal loop
shared with `BinnedSahHierarchy.traverse`. Reused through a
`BinnedSahTraversalWorkspace` (cpp: a local of the traversal).
*/
export class _BinnedSahNeverStoppingVisitor implements BinnedSahStoppingLeafVisitor {
    private visitor: BinnedSahLeafVisitor | null;

    public constructor() {
        this.visitor = null;
    }

    public setVisitor(inVisitor: BinnedSahLeafVisitor): void {
        this.visitor = inVisitor;
    }

    public visit(primitive: number, inOutBestT: number[]): boolean {
        this.visitor!.visit(primitive, inOutBestT);
        return false;
    }
}
