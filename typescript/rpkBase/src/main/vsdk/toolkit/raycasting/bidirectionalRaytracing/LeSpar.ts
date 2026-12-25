import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BiPath } from "./BiPath";
import { Spar } from "./Spar";
import { SparConfig } from "./SparConfig";
import { SparPathGroup } from "./SparPathGroup";

export class LeSpar extends Spar {
  public override init(sparConfig: SparConfig, radianceMethod: RadianceMethod | null): void {
    super.init(sparConfig, radianceMethod);

    if (sparConfig.baseConfig !== null && sparConfig.baseConfig.doLe !== 0) {
      this.parseAndInit(SparPathGroup.DISJOINT_GROUP, sparConfig.baseConfig.leRegExp);
    }

    if (sparConfig.baseConfig !== null && sparConfig.baseConfig.doWeighted !== 0) {
      this.parseAndInit(SparPathGroup.LD_GROUP, sparConfig.baseConfig.wleRegExp);
      this.sparList[SparPathGroup.LD_GROUP]?.addFirst(sparConfig.ldSpar as Spar);
    }
  }

  public override handlePath(config: SparConfig, path: BiPath): ColorRgbMutable {
    if (config.baseConfig!.doLe === 0) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }

    const color = this.evalFunction(config, this.contrib[SparPathGroup.DISJOINT_GROUP]!, path);

    if (color.average() <= Spar.ZERO_EPSILON) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }
    color.scale(this.evalPdfAndWeight(config, path) * path.computeTotalGeomFactor());
    return color;
  }

  /**
  Standard bidirectional path tracing pdf and weights
  */
  public override evalPdfAndWeight(config: SparConfig, path: BiPath): number {
    return path.evalPdfAndWeight(config.baseConfig!, null, null);
  }

  /**
  If the node is on a light source or on the background, the correct value was
  already filled in, otherwise any current value is made zero
  */
  public override getStoredRadiance(config: SparConfig, node: SimpleRaytracingPathNode): void {
    void config;
    if (node.getRayType() === PathRayType.ENVIRONMENT) {
      return;
    }

    const material = node.hit.getMaterial();

    if (material === null || !material.hasEmission()) {
      node.bsdfComp.Clear();
    }
  }
}
