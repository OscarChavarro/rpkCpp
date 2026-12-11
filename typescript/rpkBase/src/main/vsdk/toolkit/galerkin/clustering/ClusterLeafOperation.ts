import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";

export interface ClusterLeafOperation {
  apply(galerkinElement: GalerkinElement, galerkinState: GalerkinState, epsilon: number): void;
}
