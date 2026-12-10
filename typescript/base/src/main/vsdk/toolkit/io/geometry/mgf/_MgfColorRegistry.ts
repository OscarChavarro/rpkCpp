import { HashMap } from "../../../../../java/util/HashMap.js";
import { MgfColor } from "./MgfColor.js";

/**
Named MGF colors (the color contexts of "c"). The registry keeps every named
context (created by create(), dropped by reset()) and the unnamed one;
the current context is one of them.
*/
export class _MgfColorRegistry {
    private readonly namedColors: HashMap<string, MgfColor>;
    private readonly unNamedColor: MgfColor;
    private currentColor: MgfColor | null; // null after selecting an undefined name

    public constructor() {
        this.namedColors = new HashMap<string, MgfColor>();
        this.unNamedColor = new MgfColor(MgfColor.getDefault());
        this.currentColor = this.unNamedColor;
    }

    // The named context, or null when none has that name
    public find(name: string): MgfColor | null {
        return this.namedColors.get(name) ?? null;
    }

    // Creates and registers a new context for a name that find() does not know
    public create(name: string): MgfColor {
        const color = new MgfColor();
        this.namedColors.put(name, color);
        return color;
    }

    // The context the color entities change
    public getCurrentColor(): MgfColor | null {
        return this.currentColor;
    }

    public setCurrent(color: MgfColor | null): void {
        this.currentColor = color;
    }

    // The unnamed context, cleared to the default color, becomes the current one
    public selectUnnamed(): void {
        this.unNamedColor.assign(MgfColor.getDefault());
        this.currentColor = this.unNamedColor;
    }

    public reset(): void {
        this.unNamedColor.assign(MgfColor.getDefault());
        this.currentColor = this.unNamedColor;
        this.namedColors.clear();
    }
}
