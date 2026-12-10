import { HashMap } from "../../../../../java/util/HashMap.js";
import { MgfMaterial } from "./MgfMaterial.js";
import { _MgfMaterialContext } from "./_MgfMaterialContext.js";

/**
Named MGF material contexts. The registry keeps every named context (created
by create(), dropped by reset()); the default and unnamed contexts are
the registry's own, and currentMaterialContext is one of them or a named
context.
*/
export class _MgfMaterialRegistry {
    private readonly namedMaterials: HashMap<string, _MgfMaterialContext>;
    private readonly defaultMaterialContext: _MgfMaterialContext;
    private readonly unNamedMaterialContext: _MgfMaterialContext;
    private currentMaterialContext: _MgfMaterialContext | null; // null after selecting an undefined name

    public constructor() {
        this.namedMaterials = new HashMap<string, _MgfMaterialContext>();
        this.defaultMaterialContext = new _MgfMaterialContext(new MgfMaterial(), 1);
        this.unNamedMaterialContext = new _MgfMaterialContext();
        this.unNamedMaterialContext.assign(this.defaultMaterialContext);
        this.currentMaterialContext = this.unNamedMaterialContext;
    }

    // The named context, or null when none has that name
    public find(name: string): _MgfMaterialContext | null {
        return this.namedMaterials.get(name) ?? null;
    }

    // Creates and registers a new context for a name that find() does not know
    public create(name: string): _MgfMaterialContext {
        const material = new _MgfMaterialContext();
        this.namedMaterials.put(name, material);
        return material;
    }

    // The context the material entities change
    public getCurrentMaterialContext(): _MgfMaterialContext | null {
        return this.currentMaterialContext;
    }

    public setCurrent(material: _MgfMaterialContext | null): void {
        this.currentMaterialContext = material;
    }

    // The default material: a perfect two-sided black absorber
    public getDefaultMaterialContext(): _MgfMaterialContext {
        return this.defaultMaterialContext;
    }

    // The unnamed context, cleared to the default material, becomes the current one
    public selectUnnamed(): _MgfMaterialContext {
        this.unNamedMaterialContext.assign(this.defaultMaterialContext);
        this.currentMaterialContext = this.unNamedMaterialContext;
        return this.unNamedMaterialContext;
    }

    public reset(): void {
        this.unNamedMaterialContext.assign(this.defaultMaterialContext);
        this.currentMaterialContext = this.unNamedMaterialContext;
        this.namedMaterials.clear();
    }
}
