import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";

export class DensityHit {
  public x: number;
  public y: number;
  public color: ColorRgbMutable;

  public constructor();
  public constructor(x: number, y: number, col: ColorRgbMutable);
  public constructor(x?: number, y?: number, col?: ColorRgbMutable) {
    this.x = 0.0;
    this.y = 0.0;
    this.color = new ColorRgbMutable();

    if (x !== undefined && y !== undefined && col !== undefined) {
      this.init(x, y, col);
    }
  }

  public init(x: number, y: number, col: ColorRgbMutable): void {
    this.x = x;
    this.y = y;
    this.color = new ColorRgbMutable(col.getRed(), col.getGreen(), col.getBlue());
  }
}
