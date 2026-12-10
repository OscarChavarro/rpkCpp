import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfMaterial } from "./MgfMaterial.js";
import { MgfMaterialDefinition } from "./MgfMaterialDefinition.js";

/**
The materials given to the scene builder, and the one the faces being read
use. The definitions are kept in definition order: the index of one is
the builder's material handle.
*/
export class _MgfMaterialSelection {
    private readonly initialMaterial: MgfMaterialDefinition;
    private currentMaterial: MgfMaterialDefinition;
    private currentMaterialName: string;
    private readonly definitions: ArrayList<MgfMaterialDefinition>;

    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    public constructor(initialName: string, initialSided: boolean) {
        this.initialMaterial = new MgfMaterialDefinition(initialName, new MgfMaterial(), initialSided);
        this.currentMaterial = this.initialMaterial;
        this.currentMaterialName = "";
        this.definitions = new ArrayList<MgfMaterialDefinition>();
    }

    // Material of the faces being read: the initial material or one of the definitions
    public getCurrentMaterial(): MgfMaterialDefinition {
        return this.currentMaterial;
    }

    public setCurrentMaterial(material: MgfMaterialDefinition): void {
        this.currentMaterial = material;
    }

    // Name of the current material context; empty when it is unnamed
    public getCurrentMaterialName(): string {
        return this.currentMaterialName;
    }

    public setCurrentMaterialName(name: string): void {
        this.currentMaterialName = name;
    }

    // Keeps a definition; returns its index
    public addDefinition(definition: MgfMaterialDefinition): number {
        this.definitions.add(definition);
        return this.definitions.size() - 1;
    }

    public getNumberOfDefinitions(): number {
        return this.definitions.size();
    }

    public getDefinition(index: number): MgfMaterialDefinition {
        return this.definitions.get(index);
    }
}
