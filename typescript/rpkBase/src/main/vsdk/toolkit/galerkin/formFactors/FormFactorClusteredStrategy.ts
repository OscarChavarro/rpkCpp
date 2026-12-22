import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { Interaction } from "../hierarchicalModel/Interaction";
import { ShadowCache } from "../shaftCulling/ShadowCache";
import type { CubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule";
import { RpkGeometry } from "../../skin/RpkGeometry";
import type { RayExclusionSet } from "../../environment/geometry/elements/RayExclusionSet";

export class FormFactorClusteredStrategy {
  public static doConstantAreaToAreaFormFactor(
    link: Interaction,
    cubatureRuleRcv: CubatureRule,
    cubatureRuleSrc: CubatureRule,
    Gxy: number[][],
  ): void {
    const receiverElement = link.getReceiverElement();
    const sourceElement = link.getSourceElement();

    let G = 0.0;
    let gMin = Numeric.HUGE_DOUBLE_VALUE;
    let gMax = -Numeric.HUGE_DOUBLE_VALUE;

    for (let k = 0; k < cubatureRuleRcv.getNumberOfNodes(); k++) {
      let Gx = 0.0;
      for (let l = 0; l < cubatureRuleSrc.getNumberOfNodes(); l++) {
        Gx += cubatureRuleSrc.getWeight(l) * Gxy[k]![l]!;
      }
      Gx *= sourceElement.getArea();

      G += cubatureRuleRcv.getWeight(k) * Gx;

      if (Gx > gMax) {
        gMax = Gx;
      }
      if (Gx < gMin) {
        gMin = Gx;
      }
    }

    // The constant cluster kernel (0.25 cosine terms, cubature nodes on bounding box
    // corners) can produce a form factor G = K / receiverArea far above 1 for nearly
    // touching clusters (e.g. the office3 bookshelf boards, ~1 cm apart): sample node
    // pairs almost coincide and 1/(PI*d^2) explodes. Reciprocal links with G > 1 form a
    // feedback loop with gain above 1 that makes the radiosity solution diverge (red
    // glow on the shelf). Energy conservation bounds any real form factor by 1, so the
    // estimate is clamped here; legitimate links always satisfy G < 1 and are unaffected.
    if (G > 1.0) {
      G = 1.0;
    }

    link.getK()[0] = receiverElement.getArea() * G;

    link.setDeltaK(G - gMin);
    if (gMax - G > link.getDeltaK()) {
      link.setDeltaK(gMax - G);
    }
    link.setNumberOfReceiverCubaturePositions(1);
  }

  public static geomListMultiResolutionVisibility(
    _geometryOccluderList: RpkGeometry[] | null,
    _shadowCache: ShadowCache,
    _ray: Ray,
    _rcvDist: number,
    _srcSize: number,
    _minimumFeatureSize: number,
    _exclusions: RayExclusionSet,
    epsilon: number,
  ): number {
    return 1.0;
  }

  public static geometryMultiResolutionVisibility(
    _shadowCache: ShadowCache,
    _geometry: RpkGeometry,
    _ray: Ray,
    _rcvDist: number,
    _srcSize: number,
    _minimumFeatureSize: number,
    _exclusions: RayExclusionSet,
    epsilon: number,
  ): number {
    return 1.0;
  }
}
