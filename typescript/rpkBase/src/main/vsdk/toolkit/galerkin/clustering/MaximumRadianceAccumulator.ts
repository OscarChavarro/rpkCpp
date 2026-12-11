import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { ClusterLeafOperation } from "./ClusterLeafOperation";

export class MaximumRadianceAccumulator implements ClusterLeafOperation {
  private accumulatedRadiance: ColorRgbMutable;

  public constructor() {
    this.accumulatedRadiance = new ColorRgbMutable();
    this.accumulatedRadiance.clear();
  }

  public getAccumulatedRadiance(): ColorRgbMutable {
    return this.accumulatedRadiance;
  }

  public apply(
    galerkinElement: GalerkinElement,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    let rad: ColorRgbMutable;
    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL
      || galerkinState.isJacobi()) {
      rad = (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!;
    }
    else {
      rad = (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!;
    }
    this.accumulatedRadiance.maximum(this.accumulatedRadiance, rad);
  }
}
