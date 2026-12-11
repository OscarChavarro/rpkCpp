import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { Interaction } from "../hierarchicalModel/Interaction";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy";
import { ClusterLeafOperation } from "./ClusterLeafOperation";

export class OrientedGatherer implements ClusterLeafOperation {
  private readonly link: Interaction;
  private readonly sourceRadiance: ColorRgbMutable[];

  public constructor(inLink: Interaction, inSourceRadiance: ColorRgbMutable[]) {
    this.link = inLink;
    this.sourceRadiance = inSourceRadiance;
  }

  public apply(
    galerkinElement: GalerkinElement,
    _galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const areaFactor = ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon)
      / (0.25 * this.link.getReceiverElement().getArea());

    ClusterTraversalStrategy.isotropicGatherRadiance(galerkinElement, areaFactor, this.link, this.sourceRadiance);
  }
}
