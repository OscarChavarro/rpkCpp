import { ColorContext } from "./ColorContext";
import { MaterialContext } from "./MaterialContext";

/**
Named MGF material contexts. The registry owns every named context (created
by create(), dropped by reset()); the default and unnamed contexts are values
of the registry, and currentMaterialContext points to one of them or to a
named context (it never owns).
*/
export class MaterialRegistryContext {
  private namedMaterials: Map<string, MaterialContext>;
  private ownedMaterials: MaterialContext[];
  public defaultMaterialContext: MaterialContext;
  public unNamedMaterialContext: MaterialContext;
  public currentMaterialContext: MaterialContext | null;

  public constructor() {
    this.namedMaterials = new Map<string, MaterialContext>();
    this.ownedMaterials = [];
    this.defaultMaterialContext = MaterialRegistryContext.createDefaultMgfMaterialContext();
    this.unNamedMaterialContext = MaterialRegistryContext.createDefaultMgfMaterialContext();
    this.unNamedMaterialContext.copy(this.defaultMaterialContext);
    this.currentMaterialContext = this.unNamedMaterialContext;
  }

  public destroy(): void {
    this.deleteNamedMaterials();
    this.currentMaterialContext = null;
  }

  private deleteNamedMaterials(): void {
    this.ownedMaterials.length = 0;
    this.namedMaterials.clear();
  }

  public find(name: string): MaterialContext | null {
    return this.namedMaterials.get(name) ?? null;
  }

  public create(name: string): MaterialContext {
    const material = new MaterialContext();
    this.ownedMaterials.push(material);
    this.namedMaterials.set(name, material);
    return material;
  }

  public reset(): void {
    this.unNamedMaterialContext.copy(this.defaultMaterialContext);
    this.currentMaterialContext = this.unNamedMaterialContext;
    this.deleteNamedMaterials();
  }

  private static createDefaultMgfMaterialContext(): MaterialContext {
    const materialContext = new MaterialContext();
    materialContext.clock = 1;
    materialContext.sided = false;
    materialContext.nr = 1.0;
    materialContext.ni = 0.0;
    materialContext.rd = 0.0;
    materialContext.rd_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    materialContext.td = 0.0;
    materialContext.td_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    materialContext.ed = 0.0;
    materialContext.ed_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    materialContext.rs = 0.0;
    materialContext.rs_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    materialContext.rs_a = 0.0;
    materialContext.ts = 0.0;
    materialContext.ts_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    materialContext.ts_a = 0.0;
    return materialContext;
  }
}
