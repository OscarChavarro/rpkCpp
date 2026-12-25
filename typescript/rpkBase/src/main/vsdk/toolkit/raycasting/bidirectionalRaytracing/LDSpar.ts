import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BiPath } from "./BiPath";
import { Spar } from "./Spar";
import { SparConfig } from "./SparConfig";
import { SparPathGroup } from "./SparPathGroup";

export class LDSpar extends Spar {
  public override init(sparConfig: SparConfig, radianceMethod: RadianceMethod | null): void {
    super.init(sparConfig, radianceMethod);

    if (sparConfig.baseConfig === null || !(sparConfig.baseConfig.doLD !== 0 || sparConfig.baseConfig.doWeighted !== 0)) {
      return;
    }

    if (radianceMethod === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CLDSpar::mainInitApplication", "Galerkin Radiance method not active !");
    }

    if (sparConfig.baseConfig.doLD !== 0) {
      this.parseAndInit(SparPathGroup.DISJOINT_GROUP, sparConfig.baseConfig.ldRegExp);
    }

    if (sparConfig.baseConfig.doWeighted !== 0) {
      this.parseAndInit(SparPathGroup.LD_GROUP, sparConfig.baseConfig.wldRegExp);
      this.sparList[SparPathGroup.LD_GROUP]?.addFirst(sparConfig.leSpar as Spar);
    }
  }

  public override handlePath(config: SparConfig, path: BiPath): ColorRgbMutable {
    // Only path tracing paths
    if (path.lightSize !== 0 || config.baseConfig!.doLD === 0) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }

    const color = this.evalFunction(config, this.contrib[SparPathGroup.DISJOINT_GROUP]!, path);

    if (color.average() <= Spar.ZERO_EPSILON) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }
    color.scale(this.evalPdfAndWeight(config, path) * path.computeTotalGeomFactor());
    return color;
  }

  public override getStoredRadiance(config: SparConfig, node: SimpleRaytracingPathNode): void {
    node.bsdfComp.Clear();

    const patch = node.hit.getPatch();

    if (config.radianceMethod === null || patch === null) {
      return;
    }

    // (u, v) coordinates of intersection point
    const u = [0.0];
    const v = [0.0];
    const position = node.hit.getPoint();
    patch.uv(position, u, v);

    const radiance = config.radianceMethod.getRadiance(
      config.camera!, patch, u[0]!, v[0]!, node.getInDirF(), config.smoothShading, config.epsilon);

    const nonNegative = new ColorRgbMutable();
    nonNegative.maximum(radiance, new ColorRgbMutable(0.0, 0.0, 0.0));
    node.bsdfComp.Fill(nonNegative, ScatteringComponent.REFLECTION_DIFFUSE);
  }
}
