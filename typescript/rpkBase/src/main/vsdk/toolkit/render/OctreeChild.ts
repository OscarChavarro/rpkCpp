import { RpkGeometry } from "../skin/RpkGeometry";

export class OctreeChild {
  public geometry: RpkGeometry | null;
  public distance: number;

  public constructor() {
    this.geometry = null;
    this.distance = 0.0;
  }
}
