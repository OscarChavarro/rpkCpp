import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";

/**
Radiometric summary of the patches of a scene, computed once when the scene
is built (SceneBuilder) and read by the radiance methods and the tone
mapping: total surface area, largest self-emitted radiance and power, total
emitted power (background included), area-weighted average reflectivity and
the a-priori estimate of the average radiance in the scene.

Not counters: the solvers take refinement thresholds, ambient terms and
sample budgets from these values, so they change the images. Immutable
value, owned by the scene (Scene.getRadiometry).

TypeScript adaptation: the colours are ColorRgbMutable copies of the
constructor arguments; callers read them and never change them.
*/
export class SceneRadiometry {
  private readonly totalArea: number;
  private readonly maxSelfEmittedRadiance: ColorRgbMutable;
  private readonly maxSelfEmittedPower: ColorRgbMutable;
  private readonly totalEmittedPower: ColorRgbMutable;
  private readonly estimatedAverageRadiance: ColorRgbMutable;
  private readonly averageReflectivity: ColorRgbMutable;

  /** Without arguments, the summary of an empty scene: all values zero */
  public constructor(
    inTotalArea = 0.0,
    inMaxSelfEmittedRadiance: ColorRgbMutable = new ColorRgbMutable(),
    inMaxSelfEmittedPower: ColorRgbMutable = new ColorRgbMutable(),
    inTotalEmittedPower: ColorRgbMutable = new ColorRgbMutable(),
    inEstimatedAverageRadiance: ColorRgbMutable = new ColorRgbMutable(),
    inAverageReflectivity: ColorRgbMutable = new ColorRgbMutable(),
  ) {
    this.totalArea = inTotalArea;
    this.maxSelfEmittedRadiance = new ColorRgbMutable(inMaxSelfEmittedRadiance);
    this.maxSelfEmittedPower = new ColorRgbMutable(inMaxSelfEmittedPower);
    this.totalEmittedPower = new ColorRgbMutable(inTotalEmittedPower);
    this.estimatedAverageRadiance = new ColorRgbMutable(inEstimatedAverageRadiance);
    this.averageReflectivity = new ColorRgbMutable(inAverageReflectivity);
  }

  public getTotalArea(): number {
    return this.totalArea;
  }

  public getMaxSelfEmittedRadiance(): ColorRgbMutable {
    return this.maxSelfEmittedRadiance;
  }

  public getMaxSelfEmittedPower(): ColorRgbMutable {
    return this.maxSelfEmittedPower;
  }

  public getTotalEmittedPower(): ColorRgbMutable {
    return this.totalEmittedPower;
  }

  public getEstimatedAverageRadiance(): ColorRgbMutable {
    return this.estimatedAverageRadiance;
  }

  public getAverageReflectivity(): ColorRgbMutable {
    return this.averageReflectivity;
  }

  /**
  TypeScript only (a worker has no shared heap): the values as plain
  numbers, total area first and then the colours in the order of the
  constructor, for `fromValues` in the worker
  */
  public exportValues(): number[] {
    const values = [this.totalArea];
    const colors = [
      this.maxSelfEmittedRadiance,
      this.maxSelfEmittedPower,
      this.totalEmittedPower,
      this.estimatedAverageRadiance,
      this.averageReflectivity,
    ];
    for (let i = 0; i < colors.length; i++) {
      values.push(colors[i]!.getRed(), colors[i]!.getGreen(), colors[i]!.getBlue());
    }
    return values;
  }

  /** TypeScript only: the summary `exportValues` gave */
  public static fromValues(values: readonly number[]): SceneRadiometry {
    const color = (i: number): ColorRgbMutable =>
      new ColorRgbMutable(values[1 + 3 * i]!, values[2 + 3 * i]!, values[3 + 3 * i]!);
    return new SceneRadiometry(values[0]!, color(0), color(1), color(2), color(3), color(4));
  }
}
