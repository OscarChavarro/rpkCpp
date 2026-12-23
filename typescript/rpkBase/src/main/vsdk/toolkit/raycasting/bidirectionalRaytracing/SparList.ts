import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { BiPath } from "./BiPath";
import { Spar } from "./Spar";
import { SparConfig } from "./SparConfig";

/**
Sequence of the Spar objects that handle a path, visited in order. It does
not own them.
*/
export class SparList {
  private spars: Spar[];

  public constructor() {
    this.spars = [];
  }

  // Inserts spar before the current first one (as Java's List.addFirst)
  public addFirst(spar: Spar): void {
    this.spars.unshift(spar);
  }

  public clear(): void {
    this.spars.length = 0;
  }

  public handlePath(config: SparConfig, path: BiPath, fRad: ColorRgbMutable, fBpt: ColorRgbMutable): void {
    fBpt.clear();
    fRad.clear();

    for (let i = 0; i < this.spars.length; i++) {
      const spar = this.spars[i]!;
      const col = spar.handlePath(config, path);

      if (spar === config.leSpar) {
        fBpt.add(col, fBpt);
      }
      else {
        fRad.add(col, fRad);
      }
    }
  }
}
