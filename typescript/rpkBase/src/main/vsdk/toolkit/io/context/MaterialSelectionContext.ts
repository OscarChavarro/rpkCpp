import { Material } from "../../material/Material";

export class MaterialSelectionContext {
  public currentMaterial: Material | null;
  public currentMaterialName: string; // Empty when there is none
  public materials: Material[] | null;

  public constructor() {
    this.currentMaterial = null;
    this.currentMaterialName = "";
    this.materials = null;
  }
}
