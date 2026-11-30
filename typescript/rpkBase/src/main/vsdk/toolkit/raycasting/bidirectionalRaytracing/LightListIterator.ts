import { Patch } from "../../environment/geometry/elements/Patch";
import { LightList } from "./LightList";

/**
Forward cursor over the lights of a LightList, in insertion order. First()
restarts it; Next() returns null after the last light.
*/
export class LightListIterator {
  private lightList: LightList;
  private nextIndex: number;

  public constructor(list: LightList) {
    this.lightList = list;
    this.nextIndex = 0;
  }

  public First(list: LightList): Patch | null {
    this.lightList = list;
    this.nextIndex = 0;
    return this.Next();
  }

  public Next(): Patch | null {
    if (this.nextIndex >= this.lightList.size()) {
      return null;
    }
    return this.lightList.lightAt(this.nextIndex++);
  }
}
