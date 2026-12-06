import { MgfMaterialDefinition } from "../mgfBuilder/MgfMaterialDefinition";

export class MaterialSelectionContext {
  // Material of the faces being read: the initial material or one of the
  // definitions
  public currentMaterial: MgfMaterialDefinition | null;
  public currentMaterialName: string; // Empty when there is none
  // Materials given to the scene builder, in definition order: the index is
  // the builder's material handle
  public materials: MgfMaterialDefinition[] | null;

  private initialMaterial: MgfMaterialDefinition | null;

  public constructor() {
    this.currentMaterial = null;
    this.currentMaterialName = "";
    this.materials = null;
    this.initialMaterial = null;
  }

  /**
  The material of the faces read before any material is used: the scene
  builder's material with handle -1
  */
  public setInitialMaterial(name: string, sided: boolean): void {
    this.initialMaterial = new MgfMaterialDefinition(name, null, null, null, 1.0, 0.0, sided);
    this.currentMaterial = this.initialMaterial;
  }
}
