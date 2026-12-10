import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";

export class _MgfObjectContexts {
    private readonly objectNamesList: ArrayList<string>; // Innermost object last

    public constructor() {
        this.objectNamesList = new ArrayList<string>();
    }

    public pushName(name: string): number {
        if (!this.objectNamesList.add(name)) {
            return MgfError.MGF_ERROR_OUT_OF_MEMORY;
        }
        return MgfError.MGF_OK;
    }

    public popName(): number {
        const count = this.objectNamesList.size();
        if (count < 1) {
            return MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
        }
        this.objectNamesList.remove(count - 1);
        return MgfError.MGF_OK;
    }

    public clear(): void {
        this.objectNamesList.clear();
    }

    public getNumberOfOpenObjects(): number {
        return this.objectNamesList.size();
    }

    // Name of the innermost open object; there must be one
    public getInnermostName(): string {
        return this.objectNamesList.get(this.objectNamesList.size() - 1);
    }
}
