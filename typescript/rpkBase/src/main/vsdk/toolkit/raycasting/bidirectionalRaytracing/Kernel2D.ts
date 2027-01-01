import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd";
import { ScreenBuffer } from "../../scene/builder/ScreenBuffer";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class Kernel2D {
  private static readonly M_2_PI = 2.0 / globalThis.Math.PI;

  private kernelSize: number;
  private squaredKernelSize: number;
  private inverseSquaredKernelSize: number;
  private weight: number;

  public constructor() {
    this.kernelSize = 1.0;
    this.squaredKernelSize = 1.0;
    this.inverseSquaredKernelSize = 1.0;
    this.weight = 1.0;
    this.Init(1.0, 1.0);
  }

  public Init(h: number, w: number): void {
    this.kernelSize = h;
    this.weight = w;

    this.squaredKernelSize = h * h;
    this.inverseSquaredKernelSize = 1.0 / this.squaredKernelSize;
  }

  public SetH(newH: number): void {
    this.Init(newH, this.weight);
  }

  public Evaluate(point: Vector2Dd, center: Vector2Dd): number {
    let tp = point.subtract(center).lengthSquared();

    if (tp < this.squaredKernelSize) {
      tp = 1.0 - tp * this.inverseSquaredKernelSize;
      tp = Kernel2D.M_2_PI * tp * this.inverseSquaredKernelSize;
      return tp;
    }
    return 0.0;
  }

  public cover(point: Vector2Dd, scale: number, col: ColorRgbMutable, screen: ScreenBuffer): void {
    const nxMinV = [0];
    const nxMaxV = [0];
    const nyMinV = [0];
    const nyMaxV = [0];
    const addCol = new ColorRgbMutable();

    screen.getPixel(point.x() - this.kernelSize, point.y() - this.kernelSize, nxMinV, nyMinV);
    screen.getPixel(point.x() + this.kernelSize, point.y() + this.kernelSize, nxMaxV, nyMaxV);

    const nxMin = nxMinV[0]!;
    const nxMax = nxMaxV[0]!;
    const nyMin = nyMinV[0]!;
    const nyMax = nyMaxV[0]!;

    for (let nx = nxMin; nx <= nxMax; nx++) {
      for (let ny = nyMin; ny <= nyMax; ny++) {
        if (nx >= 0 && ny >= 0 && nx < screen.getHRes() && ny < screen.getVRes()) {
          const center = screen.getPixelCenter(nx, ny);
          const factor = scale * this.Evaluate(point, center);
          addCol.scaledCopy(factor, col);
          screen.add(nx, ny, addCol);
        }
      }
    }
  }

  public varCover(
    center: Vector2Dd,
    color: ColorRgbMutable,
    ref: ScreenBuffer,
    dest: ScreenBuffer,
    totalSamples: number,
    scaleSamples: number,
    epsilon: number,
    baseSize: number
  ): void {
    const screenScale = globalThis.Math.max(ref.getPixXSize(), ref.getPixYSize());
    const B = baseSize * screenScale;

    const Bn = B * globalThis.Math.pow(scaleSamples, -1.5 / 5.0);

    let h: number;

    const fe = ref.getBiLinear(center.x(), center.y());

    const avgFe = fe.average();
    const avgG = color.average();

    if (avgFe > epsilon) {
      h = Bn * globalThis.Math.sqrt(avgG / avgFe);
    }
    else {
      const maxRatio = 20.0;
      h = Bn * maxRatio * screenScale;
      process.stdout.write("MaxRatio... h = " + (h / screenScale) + "\n");
    }

    h = globalThis.Math.max(1.0 * screenScale, h);

    this.SetH(h);

    this.cover(center, 1.0 / totalSamples, color, dest);
  }
}
