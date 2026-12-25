import { String as JavaString } from "@vitral/base/java/lang/String";
import type { Cie } from "@vitral/base/vsdk/toolkit/common/color/Cie";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Numeric";
import { PatchRadiometry } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/PatchRadiometry";
import { Patch } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Patch";
import { ToneMapAdaptationMethod } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMapAdaptationMethod";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import type { SceneRadiometry } from "rpk-base/dist/vsdk/toolkit/scene/SceneRadiometry";
import { LuminanceArea } from "./LuminanceArea";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

/**
Estimate static adaptation luminance in the current scene
*/
export class Adaptation {
  private static numEntries = 0;
  private static logAreaLum = 0.0;
  private static lumArea: LuminanceArea[] | null = null;
  private static lumAreaIndex = 0;
  private static lumMin = Number.MAX_VALUE; // Note Double.MAX_VALUE; will cause an issue here
  private static lumMax = 0.0;
  private static patchRadianceEstimate: ((patch: Patch) => ColorRgbMutable) | null = null;
  private static sceneRadiometry: SceneRadiometry | null = null; // Of the scene being estimated

  private constructor() {
  }

  /**
  A-priori estimate of a patch's radiance
  */
  private static initRadianceEstimate(patch: Patch): ColorRgbMutable {
    const allXxdfComponents = ScatteringComponent.DIFFUSE
      | ScatteringComponent.GLOSSY
      | ScatteringComponent.SPECULAR;
    const allBsdfComponents = ScatteringComponent.REFLECTION_DIFFUSE
      | ScatteringComponent.REFLECTION_GLOSSY
      | ScatteringComponent.REFLECTION_SPECULAR
      | ScatteringComponent.TRANSMISSION_DIFFUSE
      | ScatteringComponent.TRANSMISSION_GLOSSY
      | ScatteringComponent.TRANSMISSION_SPECULAR;

    const E = PatchRadiometry.averageEmittance(patch, allXxdfComponents);
    const R = PatchRadiometry.averageNormalAlbedo(patch, allBsdfComponents);
    const radiance = new ColorRgbMutable();

    radiance.scalarProduct(R, Adaptation.sceneRadiometry!.getEstimatedAverageRadiance());
    radiance.addScaled(radiance, (1.0 / globalThis.Math.PI), E);
    return radiance;
  }

  private static patchBrightnessEstimate(patch: Patch, colorSpace: Cie, epsilon: number): number {
    const radiance = (Adaptation.patchRadianceEstimate as (patch: Patch) => ColorRgbMutable)(patch);
    let brightness = colorSpace.spectrumLuminance(radiance.getRed(), radiance.getGreen(), radiance.getBlue());
    if (brightness < epsilon) {
      brightness = epsilon;
    }
    return brightness;
  }

  private static patchComputeLogAreaLum(patch: Patch, colorSpace: Cie, epsilon: number): void {
    const brightness = Adaptation.patchBrightnessEstimate(patch, colorSpace, epsilon);
    // Area-weighted sum of log(L_w) over the patches, for E{log(L_w)} of [TUMB1993](11)
    Adaptation.logAreaLum += patch.getArea() * globalThis.Math.log(brightness);
  }

  private static patchFillLumArea(patch: Patch, colorSpace: Cie, epsilon: number): void {
    const brightness = Adaptation.patchBrightnessEstimate(patch, colorSpace, epsilon);

    const entry = (Adaptation.lumArea as LuminanceArea[])[Adaptation.lumAreaIndex]!;
    entry.luminance = brightness;
    entry.area = patch.getArea();

    Adaptation.lumMin = globalThis.Math.min(Adaptation.lumMin, entry.luminance);
    Adaptation.lumMax = globalThis.Math.max(Adaptation.lumMax, entry.luminance);

    Adaptation.lumAreaIndex++;
    Adaptation.numEntries++;
  }

  /**
  Computes the static adaptation luminance value choosing the median value
  of area-weighted luminance values. Needs a correct
  total area of the scene, totalArea.
  */
  private static meanAreaWeightedLuminance(pairs: LuminanceArea[], numPairs: number, totalArea: number): number {
    if (numPairs <= 0) {
      return 0.0;
    }

    const areaMax = totalArea / 2.0;
    let areaCnt = 0.0;
    let pairIndex = 0;

    pairs
      .slice(0, numPairs)
      .sort((la1, la2) => la1.luminance - la2.luminance)
      .forEach((value, index) => {
        pairs[index] = value;
      });

    while (pairIndex < numPairs && areaCnt < areaMax) {
      areaCnt += pairs[pairIndex]!.area;
      pairIndex++;
    }

    if (pairIndex === 0) {
      return pairs[0]!.luminance;
    }
    return pairs[pairIndex - 1]!.luminance;
  }

  /**
  Estimates adaptation luminance in the current scene using the current
  adaption estimation method in toneMapOptions.staticAdaptationMethod
  'patch_radiance' is a pointer to a routine that computes the radiance
  emitted by a patch. The result is filled in toneMapOptions.realWorldAdaptionLuminance
  */
  private static estimateSceneAdaptation(
    patchRadiance: (patch: Patch) => ColorRgbMutable,
    scenePatches: Patch[] | null,
    radiometry: SceneRadiometry,
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): void {
    Adaptation.patchRadianceEstimate = patchRadiance;
    Adaptation.sceneRadiometry = radiometry;
    const numberOfPatches = scenePatches !== null ? scenePatches.length : 0;

    switch (toneMapOptions.getStaticAdaptationMethod()) {
      case ToneMapAdaptationMethod.TMA_NONE:
        break;
      case ToneMapAdaptationMethod.TMA_AVERAGE: {
        // Static adaptation after [TUMB1993] J. Tumblin, H.E. Rushmeier. Tone
        // Reproduction for Realistic Images, IEEE Computer Graphics and
        // Applications, 13:6, 1993, pp. 42-48 (as the original RenderPark
        // code says, "Gibson's static adaptation after Tumblin[1993]")
        Adaptation.logAreaLum = 0.0;
        for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
          Adaptation.patchComputeLogAreaLum(scenePatches[i]!, toneMapOptions.getColorSpace(), epsilon);
        }
        // Equation [TUMB1993](11): log10(L_wa) = E{log10(L_w)} + 0.84, the
        // 8.4 dB "brightness constancy" contour of Stevens' data. This code,
        // as the original RenderPark code, averages natural logarithms and
        // adds 0.84 to the natural logarithm: L_wa comes out e^0.84 (2.3)
        // times the geometric mean, not 10^0.84 (6.9) times as in [TUMB1993]
        toneMapOptions.setRealWorldAdaptionLuminance(globalThis.Math.exp(Adaptation.logAreaLum / radiometry.getTotalArea() + 0.84));
        break;
      }
      case ToneMapAdaptationMethod.TMA_MEDIAN: {
        // Area-weighted median of the patch luminances: a RenderPark choice
        // without a published source. [TUMB1999b] (J. Tumblin, J.K. Hodgins,
        // B.K. Guenter. Two Methods for Display of High Contrast Images,
        // ACM Transactions on Graphics, 18:1, 1999), section 5, uses the
        // log average instead
        const la = new Array<LuminanceArea>(numberOfPatches);
        for (let i = 0; i < numberOfPatches; i++) {
          la[i] = new LuminanceArea();
        }

        Adaptation.lumArea = la;
        Adaptation.lumAreaIndex = 0;
        Adaptation.numEntries = 0;
        for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
          Adaptation.patchFillLumArea(scenePatches[i]!, toneMapOptions.getColorSpace(), epsilon);
        }
        toneMapOptions.setRealWorldAdaptionLuminance(Adaptation.meanAreaWeightedLuminance(la, numberOfPatches, radiometry.getTotalArea()));
        break;
      }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "sceneBuilderComputeStats", JavaString.format("unknown static adaptation method %s", toneMapOptions.getStaticAdaptationMethod()).toString());
    }
  }

  /**
  Same as Adaptation::estimateSceneAdaptation, but uses some a-priori estimate for the radiance emitted by a patch.
  Used when loading a new scene
  */
  public static initSceneAdaptation(
    scenePatches: Patch[] | null,
    radiometry: SceneRadiometry,
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): void {
    Adaptation.estimateSceneAdaptation(Adaptation.initRadianceEstimate, scenePatches, radiometry, toneMapOptions, epsilon);
  }
}
