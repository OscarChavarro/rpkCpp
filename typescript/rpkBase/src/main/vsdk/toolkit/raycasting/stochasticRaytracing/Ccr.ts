/**
Constant Control Radiosity
*/

import { System } from "../../../../java/lang/System";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import type { Cie } from "@vitral/base/vsdk/toolkit/common/color/Cie";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Patch } from "../../environment/geometry/elements/Patch";
import { McradP } from "./McradP";
import { StochasticRadiosityElement } from "./StochasticRadiosityElement";
import { StochasticRelaxation } from "./StochasticRelaxation";
import { StochasticRaytracingMethod } from "./StochasticRaytracingMethod";

export class Ccr {
  private constructor() {
  }

  private static readonly NUMBER_OF_INTERVALS = 10;
  private static getRadianceCallback: ((element: StochasticRadiosityElement) => ColorRgbMutable[] | null) | null = null;
  private static getScalingCallback: ((element: StochasticRadiosityElement) => ColorRgbMutable | null) | null = null;

  public static initialControlRadiosityRecursive(
    element: StochasticRadiosityElement,
    minRad: ColorRgbMutable,
    maxRad: ColorRgbMutable,
    fMin: ColorRgbMutable,
    fMax: ColorRgbMutable,
    totalFluxColor: ColorRgbMutable,
    maxRadColor: ColorRgbMutable,
    area: number[]
  ): void {
    void minRad;
    void maxRad;
    void fMin;
    void fMax;

    if (element.getRegularSubElements() === null) {
      const rad = Ccr.getRadianceCallback!(element)![0]!;
      let weightedArea = element.getArea();
      if (
        StochasticRelaxation.activeState().importanceDriven !== 0
        && StochasticRelaxation.activeState().method !== StochasticRaytracingMethod.RANDOM_WALK_RADIOSITY_METHOD
      ) {
        weightedArea *= (element.importance - element.sourceImportance);
      }
      totalFluxColor.addScaled(totalFluxColor, weightedArea, rad);
      area[0]! += weightedArea;
      maxRadColor.maximum(maxRadColor, rad);
    }
    else {
      for (let i = 0; i < 4; i++) {
        Ccr.initialControlRadiosityRecursive(
          element.getRegularSubElements()![i] as StochasticRadiosityElement,
          minRad,
          maxRad,
          fMin,
          fMax,
          totalFluxColor,
          maxRadColor,
          area
        );
      }
    }
  }

  /**
Initial guess for constant control radiance value
*/
  public static initialControlRadiosity(
    minRad: ColorRgbMutable,
    maxRad: ColorRgbMutable,
    fMin: ColorRgbMutable,
    fMax: ColorRgbMutable,
    scenePatches: ArrayList<Patch>
  ): void {
    const totalFluxColor = new ColorRgbMutable();
    const maxRadColor = new ColorRgbMutable();
    const area = [0.0];
    totalFluxColor.clear();
    maxRadColor.clear();

    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      Ccr.initialControlRadiosityRecursive(
        McradP.topLevelStochasticRadiosityElement(scenePatches.get(i)) as StochasticRadiosityElement,
        minRad,
        maxRad,
        fMin,
        fMax,
        totalFluxColor,
        maxRadColor,
        area
      );
    }

    minRad.clear();
    fMin.set(totalFluxColor.getRed(), totalFluxColor.getGreen(), totalFluxColor.getBlue());

    maxRad.set(maxRadColor.getRed(), maxRadColor.getGreen(), maxRadColor.getBlue());
    fMax.scaledCopy(area[0]!, maxRadColor);
    fMax.subtract(fMax, totalFluxColor);
  }

  public static refineComponent(
    minRad: number[],
    maxRad: number[],
    fMin: number[],
    fMax: number[],
    f: number[],
    rad: number[]
  ): void {
    let iMin: number;

    fMax[0] = f[0]!;
    fMin[0] = f[0]!;
    iMin = 0;
    for (let i = 1; i <= Ccr.NUMBER_OF_INTERVALS; i++) {
      if (f[i]! < fMin[0]!) {
        fMin[0] = f[i]!;
        iMin = i;
      }
      if (f[i]! > fMax[0]!) {
        fMax[0] = f[i]!;
      }
    }

    if (iMin === 0) {
      minRad[0] = rad[0]!;
      maxRad[0] = rad[1]!;
    }
    else if (iMin === Ccr.NUMBER_OF_INTERVALS) {
      minRad[0] = rad[Ccr.NUMBER_OF_INTERVALS - 1]!;
      maxRad[0] = rad[Ccr.NUMBER_OF_INTERVALS]!;
    }
    else {
      if (f[iMin - 1]! < f[iMin + 1]!) {
        minRad[0] = rad[iMin - 1]!;
        maxRad[0] = rad[iMin]!;
      }
      else {
        minRad[0] = rad[iMin]!;
        maxRad[0] = rad[iMin + 1]!;
      }
    }
  }

  public static refineControlRadiosityRecursive(
    element: StochasticRadiosityElement,
    colorOne: ColorRgbMutable,
    rad: ColorRgbMutable[],
    f: ColorRgbMutable[]
  ): void {
    if (element.getRegularSubElements() === null) {
      const B = Ccr.getRadianceCallback!(element)![0]!;
      const s = Ccr.getScalingCallback !== null ? Ccr.getScalingCallback(element)! : colorOne;
      let weightedArea = element.getArea();
      if (
        StochasticRelaxation.activeState().importanceDriven !== 0
        && StochasticRelaxation.activeState().method !== StochasticRaytracingMethod.RANDOM_WALK_RADIOSITY_METHOD
      ) {
        weightedArea *= (element.importance - element.sourceImportance);
      }
      for (let i = 0; i <= Ccr.NUMBER_OF_INTERVALS; i++) {
        const t = new ColorRgbMutable();
        t.scalarProduct(s, rad[i]!);
        t.subtract(B, t);
        t.abs();
        f[i]!.addScaled(f[i]!, weightedArea, t);
      }
    }
    else {
      for (let i = 0; i < 4; i++) {
        Ccr.refineControlRadiosityRecursive(element.getRegularSubElements()![i] as StochasticRadiosityElement, colorOne, rad, f);
      }
    }
  }

  /**
Finds sub-interval containing optimal constant control radiosity value
Uses regular interval subdivision (generalisation of the bisection
method). Does so component wise
*/
  public static refineControlRadiosity(
    minRad: ColorRgbMutable,
    maxRad: ColorRgbMutable,
    fMin: ColorRgbMutable,
    fMax: ColorRgbMutable,
    scenePatches: ArrayList<Patch>
  ): void {
    const colorOne = new ColorRgbMutable();
    const f = new Array<ColorRgbMutable>(Ccr.NUMBER_OF_INTERVALS + 1);
    const rad = new Array<ColorRgbMutable>(Ccr.NUMBER_OF_INTERVALS + 1);
    const d = new ColorRgbMutable();

    colorOne.setMonochrome(1.0);

    d.subtract(maxRad, minRad);
    for (let i = 0; i <= Ccr.NUMBER_OF_INTERVALS; i++) {
      f[i] = new ColorRgbMutable();
      f[i]!.clear();
      rad[i] = new ColorRgbMutable();
      rad[i]!.addScaled(minRad, i / Ccr.NUMBER_OF_INTERVALS, d);
    }

    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      Ccr.refineControlRadiosityRecursive(
        McradP.topLevelStochasticRadiosityElement(scenePatches.get(i)) as StochasticRadiosityElement,
        colorOne,
        rad,
        f
      );
    }

    for (let s = 0; s < 3; s++) {
      const fc = new Array<number>(Ccr.NUMBER_OF_INTERVALS + 1);
      const radC = new Array<number>(Ccr.NUMBER_OF_INTERVALS + 1);
      for (let i = 0; i <= Ccr.NUMBER_OF_INTERVALS; i++) {
        switch (s) {
          case 0:
            fc[i] = f[i]!.getRed();
            radC[i] = rad[i]!.getRed();
            break;
          case 1:
            fc[i] = f[i]!.getGreen();
            radC[i] = rad[i]!.getGreen();
            break;
          case 2:
            fc[i] = f[i]!.getBlue();
            radC[i] = rad[i]!.getBlue();
            break;
          default:
            break;
        }
      }
      switch (s) {
        case 0: {
          const min = [minRad.getRed()];
          const max = [maxRad.getRed()];
          const fMinC = [fMin.getRed()];
          const fMaxC = [fMax.getRed()];
          Ccr.refineComponent(min, max, fMinC, fMaxC, fc, radC);
          minRad.setRed(min[0]!);
          maxRad.setRed(max[0]!);
          fMin.setRed(fMinC[0]!);
          fMax.setRed(fMaxC[0]!);
          break;
        }
        case 1: {
          const min = [minRad.getGreen()];
          const max = [maxRad.getGreen()];
          const fMinC = [fMin.getGreen()];
          const fMaxC = [fMax.getGreen()];
          Ccr.refineComponent(min, max, fMinC, fMaxC, fc, radC);
          minRad.setGreen(min[0]!);
          maxRad.setGreen(max[0]!);
          fMin.setGreen(fMinC[0]!);
          fMax.setGreen(fMaxC[0]!);
          break;
        }
        case 2: {
          const min = [minRad.getBlue()];
          const max = [maxRad.getBlue()];
          const fMinC = [fMin.getBlue()];
          const fMaxC = [fMax.getBlue()];
          Ccr.refineComponent(min, max, fMinC, fMaxC, fc, radC);
          minRad.setBlue(min[0]!);
          maxRad.setBlue(max[0]!);
          fMin.setBlue(fMinC[0]!);
          fMax.setBlue(fMaxC[0]!);
          break;
        }
        default:
          break;
      }
    }
  }

  /**
Determines and returns optimal constant control radiosity value for
the given radiance distribution: this is, the value of beta that
minimises F(beta) = sum over all patches P of P->area times
absolute value of (globalGetRadiance(P) - globalGetScaling(P) * beta).

- getRadiance() returns the radiance to be propagated from a
given ELEMENT.
- getScaling() returns a scale factor (per color component) to be
multiplied with the radiance of the element. If getScaling is a nullptr
pointer, no scaling is applied. Scaling is used in the context of
random walk radiosity
*/
  public static determineControlRadiosity(
    getRadiance: ((element: StochasticRadiosityElement) => ColorRgbMutable[] | null) | null,
    getScaling: ((element: StochasticRadiosityElement) => ColorRgbMutable | null) | null,
    scenePatches: ArrayList<Patch>,
    colorSpace: Cie
  ): ColorRgbMutable {
    const minRad = new ColorRgbMutable();
    const maxRad = new ColorRgbMutable();
    const fMin = new ColorRgbMutable();
    const fMax = new ColorRgbMutable();
    const beta = new ColorRgbMutable();
    const delta = new ColorRgbMutable();
    const eps = 0.001;
    let sweep = 0;

    Ccr.getRadianceCallback = getRadiance;
    Ccr.getScalingCallback = getScaling;
    beta.clear();
    if (Ccr.getRadianceCallback === null) {
      return beta;
    }

    process.stderr.write("Determining optimal control radiosity value ... ");
    Ccr.initialControlRadiosity(minRad, maxRad, fMin, fMax, scenePatches);

    delta.subtract(fMax, fMin);
    delta.addScaled(delta, (-eps), fMin);
    while ((delta.maximumComponent() > 0.0) || sweep < 4) {
      sweep++;
      Ccr.refineControlRadiosity(minRad, maxRad, fMin, fMax, scenePatches);
      delta.subtract(fMax, fMin);
      delta.addScaled(delta, (-eps), fMin);
    }

    beta.add(minRad, maxRad);
    beta.scale(0.5);
    beta.print(System.err);
    System.err.printf(" (%g lux)", globalThis.Math.PI * colorSpace.spectrumLuminance(beta.getRed(), beta.getGreen(), beta.getBlue()));
    System.err.printf("\n");
    return beta;
  }
}
