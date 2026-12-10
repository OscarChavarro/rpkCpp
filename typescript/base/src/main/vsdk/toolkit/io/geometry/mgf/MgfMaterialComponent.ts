import { MgfColor } from "./MgfColor.js";

/**
One component of an MGF material ("rd", "td", "ed", "rs" or "ts"): its
photometric value (a reflectance or transmittance from 0 to 1, or an
emittance in lumens / m^2), the color it was given with, and for "rs" and
"ts" the roughness (0 for the other components). It does not change.
*/
export class MgfMaterialComponent {
    private readonly value: number;
    private readonly color: MgfColor;
    private readonly roughness: number;

    /** Zero, of the default color; or the given value, color and roughness */
    public constructor();
    public constructor(inValue: number, inColor: MgfColor, inRoughness: number);
    public constructor(inValue?: number, inColor?: MgfColor, inRoughness?: number) {
        if (inValue === undefined || inColor === undefined || inRoughness === undefined) {
            this.value = 0.0;
            this.color = new MgfColor(MgfColor.getDefault());
            this.roughness = 0.0;
        } else {
            this.value = inValue;
            this.color = new MgfColor(inColor);
            this.roughness = inRoughness;
        }
    }

    public getValue(): number {
        return this.value;
    }

    // Not to be changed: a copy of the color given
    public getColor(): MgfColor {
        return this.color;
    }

    public getRoughness(): number {
        return this.roughness;
    }
}
