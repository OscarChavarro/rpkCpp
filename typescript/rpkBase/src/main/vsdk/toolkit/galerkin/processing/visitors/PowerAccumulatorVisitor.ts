import { ColorRgbMutable } from "../../../common/color/ColorRgbMutable";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { GalerkinElement } from "../../GalerkinElement";
import { GalerkinIterationMethod } from "../../GalerkinIterationMethod";
import { GalerkinState } from "../../GalerkinState";
import { ClusterLeafVisitor } from "./ClusterLeafVisitor";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";

export class PowerAccumulatorVisitor implements ClusterLeafVisitor {
  private readonly sourceRadiance: ColorRgbMutable;
  private readonly samplePoint: Vector3Dd;
  private readonly accumulatedRadiance: ColorRgbMutable;

  public constructor(inSourceRadiance: ColorRgbMutable, inSamplePoint: Vector3Dd) {
    this.sourceRadiance = inSourceRadiance;
    this.samplePoint = inSamplePoint;
    this.accumulatedRadiance = new ColorRgbMutable();
    this.accumulatedRadiance.clear();
  }

  public getAccumulatedRadiance(): ColorRgbMutable {
    return this.accumulatedRadiance;
  }

  public visit(
    galerkinElement: GalerkinElement,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    let dir = new Vector3Dd();
    dir = this.samplePoint.subtract((galerkinElement.getPatch() as NonNullable<GalerkinElement["patch"]>).midPoint());
    const dist = dir.length();
    let srcOs: number;
    if (dist < epsilon) {
      srcOs = 1.0;
    }
    else {
      srcOs = dir.dotProduct((galerkinElement.getPatch() as NonNullable<GalerkinElement["patch"]>).getNormal()) / dist;
    }
    if (srcOs <= 0.0) {
      return;
    }

    let rad: ColorRgbMutable;
    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL
      || galerkinState.isJacobi()) {
      rad = (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!;
    }
    else {
      rad = (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!;
    }

    this.accumulatedRadiance.addScaled(this.sourceRadiance, srcOs * galerkinElement.getArea(), rad);
  }
}
