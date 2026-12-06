import type { PersistenceElement, PersistenceLabelType } from "./PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.PersistenceLabel`.

A label started by `PersistenceElement.startLabel`. Closing it ends it, as
giving it to `PersistenceElement.endLabel` does.
*/
export class PersistenceLabel {
    /** The label of the implementations that ignore labels. */
    public static readonly NONE = new PersistenceLabel(null, -1, "", "");

    /**
    @param owner the element that started the label, or null for a label
    whose end is not reported
    @param id the identifier of the label in its element
    @param typeName the qualified name of the class of the labeled entity
    @param name the role of the labeled data in that entity
    */
    public constructor(
        private readonly owner: PersistenceElement | null,
        private readonly id: number,
        private readonly typeName: string,
        private readonly name: string,
    ) {}

    /** The name of a label type: the class name, or the given name. */
    public static typeNameOf(type: PersistenceLabelType): string {
        return typeof type === "string" ? type : type.name;
    }

    public getId(): number {
        return this.id;
    }

    public getTypeName(): string {
        return this.typeName;
    }

    public getName(): string {
        return this.name;
    }

    public close(): void {
        this.owner?.endLabel(this);
    }
}
