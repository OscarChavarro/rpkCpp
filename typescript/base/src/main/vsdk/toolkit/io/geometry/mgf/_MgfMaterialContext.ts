import { MgfMaterial } from "./MgfMaterial.js";

/**
An MGF material context ("m"): a material, and a counter of its changes
since the faces last used it, which tells the reader when the scene builder
needs a new definition
*/
export class _MgfMaterialContext {
    private material: MgfMaterial;
    private clock: number;

    public constructor();
    public constructor(inMaterial: MgfMaterial, inClock: number);
    public constructor(inMaterial?: MgfMaterial, inClock?: number) {
        if (inMaterial === undefined || inClock === undefined) {
            this.material = new MgfMaterial();
            this.clock = 0;
        } else {
            this.material = new MgfMaterial(inMaterial);
            this.clock = inClock;
        }
    }

    // This context takes the material and the clock of another, as the C++
    // assignment does
    public assign(other: _MgfMaterialContext): void {
        this.material = new MgfMaterial(other.material);
        this.clock = other.clock;
    }

    // The material to change; markChanged() counts the change
    public getMaterial(): MgfMaterial {
        return this.material;
    }

    // The context takes another material: one change more
    public replaceMaterial(value: MgfMaterial): void {
        this.material = new MgfMaterial(value);
        this.clock++;
    }

    public getClock(): number {
        return this.clock;
    }

    public markChanged(): void {
        this.clock++;
    }

    // The faces use the material as it is
    public markUsed(): void {
        this.clock = 0;
    }
}
