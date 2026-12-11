import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy";
import { ClusterLeafOperation } from "./ClusterLeafOperation";

export class ProjectedAreaAccumulator implements ClusterLeafOperation {
  private totalProjectedArea: number;

  public constructor() {
    this.totalProjectedArea = 0.0;
  }

  public apply(
    galerkinElement: GalerkinElement,
    _galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    this.totalProjectedArea += ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon);
  }

  public getTotalProjectedArea(): number {
    return this.totalProjectedArea;
  }
}
