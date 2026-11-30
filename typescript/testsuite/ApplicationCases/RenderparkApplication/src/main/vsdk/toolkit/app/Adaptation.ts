import { String as JavaString } from "vitral/dist/java/lang/String";
import type { Cie } from "vitral/dist/vsdk/toolkit/common/color/Cie";
import { ColorRgbMutable } from "rpk-base/dist/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Numeric";
import { Statistics } from "rpk-base/dist/vsdk/toolkit/common/statistics/Statistics";
import { BsdfComponent } from "rpk-base/dist/vsdk/toolkit/material/BsdfComponent";
import { XxdfComponentFlag } from "rpk-base/dist/vsdk/toolkit/material/XxdfComponentFlag";
import { PatchVisitor } from "rpk-base/dist/vsdk/toolkit/numericalAnalysis/PatchVisitor";
import { Patch } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Patch";
import { ToneMapAdaptationMethod } from "rpk-base/dist/vsdk/toolkit/tonemap/ToneMapAdaptationMethod";
import { ToneMappingContext } from "rpk-base/dist/vsdk/toolkit/tonemap/ToneMappingContext";
import { LuminanceArea } from "./LuminanceArea";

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

  private constructor() {
  }

  /**
  A-priori estimate of a patch's radiance
  */
  private static initRadianceEstimate(patch: Patch): ColorRgbMutable {
    const allXxdfComponents = XxdfComponentFlag.DIFFUSE_COMPONENT
      | XxdfComponentFlag.GLOSSY_COMPONENT
      | XxdfComponentFlag.SPECULAR_COMPONENT;
    const allBsdfComponents = BsdfComponent.BRDF_DIFFUSE_COMPONENT
      | BsdfComponent.BRDF_GLOSSY_COMPONENT
      | BsdfComponent.BRDF_SPECULAR_COMPONENT
      | BsdfComponent.BTDF_DIFFUSE_COMPONENT
      | BsdfComponent.BTDF_GLOSSY_COMPONENT
      | BsdfComponent.BTDF_SPECULAR_COMPONENT;

    const E = PatchVisitor.averageEmittance(patch, allXxdfComponents);
    const R = PatchVisitor.averageNormalAlbedo(patch, allBsdfComponents);
    const radiance = new ColorRgbMutable();

    radiance.scalarProduct(R, Statistics.instance().radiance.estimatedAverageRadiance);
    radiance.addScaled(radiance, (1.0 / globalThis.Math.PI), E);
    return radiance;
  }

  private static patchBrightnessEstimate(patch: Patch, colorSpace: Cie, epsilon: number): number {
    const radiance = (Adaptation.patchRadianceEstimate as (patch: Patch) => ColorRgbMutable)(patch);
    let brightness = colorSpace.spectrumLuminance(radiance.r, radiance.g, radiance.b);
    if (brightness < epsilon) {
      brightness = epsilon;
    }
    return brightness;
  }

  private static patchComputeLogAreaLum(patch: Patch, colorSpace: Cie, epsilon: number): void {
    const brightness = Adaptation.patchBrightnessEstimate(patch, colorSpace, epsilon);
    // Equation [TUMB1999b](7): log(Lwa) as mean(log(Lw)), here area-weighted over patches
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
  Statistics::instance().radiance.totalArea.
  */
  private static meanAreaWeightedLuminance(pairs: LuminanceArea[], numPairs: number): number {
    if (numPairs <= 0) {
      return 0.0;
    }

    const areaMax = Statistics.instance().radiance.totalArea / 2.0;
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
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): void {
    Adaptation.patchRadianceEstimate = patchRadiance;

    switch (toneMapOptions.staticAdaptationMethod) {
      case ToneMapAdaptationMethod.TMA_NONE:
        break;
      case ToneMapAdaptationMethod.TMA_AVERAGE: {
        // Gibson's static adaptation after [TUMB1999b]
        Adaptation.logAreaLum = 0.0;
        for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
          Adaptation.patchComputeLogAreaLum(scenePatches[i]!, toneMapOptions.getColorSpace(), epsilon);
        }
        // Equation [TUMB1999b](7): convert mean log-luminance back to luminance domain
        toneMapOptions.realWorldAdaptionLuminance =
          globalThis.Math.exp(Adaptation.logAreaLum / Statistics.instance().radiance.totalArea + 0.84);
        break;
      }
      case ToneMapAdaptationMethod.TMA_MEDIAN: {
        // Static adaptation inspired by [TUMB1999b]
        let pairCount = Statistics.instance().reader.numberOfPatches;
        if (pairCount <= 0) {
          pairCount = scenePatches === null ? 0 : scenePatches.length;
        }
        const la = new Array<LuminanceArea>(pairCount);
        for (let i = 0; i < pairCount; i++) {
          la[i] = new LuminanceArea();
        }

        Adaptation.lumArea = la;
        Adaptation.lumAreaIndex = 0;
        Adaptation.numEntries = 0;
        for (
          let i = 0;
          scenePatches !== null && i < scenePatches.length && Adaptation.lumAreaIndex < pairCount;
          i++
        ) {
          Adaptation.patchFillLumArea(scenePatches[i]!, toneMapOptions.getColorSpace(), epsilon);
        }
        toneMapOptions.realWorldAdaptionLuminance = Adaptation.meanAreaWeightedLuminance(la, Adaptation.numEntries);
        break;
      }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "sceneBuilderComputeStats", JavaString.vformat("unknown static adaptation method %s", [toneMapOptions.staticAdaptationMethod]));
    }
  }

  /**
  Same as Adaptation::estimateSceneAdaptation, but uses some a-priori estimate for the radiance emitted by a patch.
  Used when loading a new scene
  */
  public static initSceneAdaptation(scenePatches: Patch[] | null, toneMapOptions: ToneMappingContext, epsilon: number): void {
    Adaptation.estimateSceneAdaptation(Adaptation.initRadianceEstimate, scenePatches, toneMapOptions, epsilon);
  }
}
