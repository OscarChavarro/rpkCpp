import { RpkGeometry } from "../environment/geometry/patchHierarchy/RpkGeometry";

export class OctreeChild {
  public geometry: RpkGeometry | null;
  public distance: number;

  public constructor() {
    this.geometry = null;
    this.distance = 0.0;
  }
}
