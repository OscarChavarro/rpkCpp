import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis";
import { GalerkinElement } from "./hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "./configuration/GalerkinIterationMethod";
import { GalerkinRadianceMethod } from "./GalerkinRadianceMethod";
import { GalerkinRole } from "./hierarchicalModel/GalerkinRole";
import { GalerkinState } from "./hierarchicalModel/GalerkinState";
import { Potential } from "../render/Potential";
import { Scene } from "../scene/Scene";
import { ElementFlags } from "../environment/geometry/elements/ElementFlags";
import { Patch } from "../environment/geometry/elements/Patch";
import { GatheringStrategy } from "./GatheringStrategy";
import { HierarchicalRefinementStrategy } from "./refinement/HierarchicalRefinementStrategy";
import { LinkingClusteredStrategy } from "./linking/LinkingClusteredStrategy";

export class GatheringClusteredStrategy extends GatheringStrategy {
  private static updatePotential(cluster: GalerkinElement): number {
    if ((cluster.getFlags() & ElementFlags.IS_CLUSTER_MASK) !== 0) {
      cluster.setPotential(0.0);
      for (let i = 0; cluster.getIrregularSubElements() !== null && i < cluster.getIrregularSubElements()!.length; i++) {
        if (!(cluster.getIrregularSubElements()![i] instanceof GalerkinElement)) {
          continue;
        }
        const subCluster = cluster.getIrregularSubElements()![i] as GalerkinElement;
        cluster.setPotential(cluster.getPotential() + (subCluster.getArea() * GatheringClusteredStrategy.updatePotential(subCluster)));
      }
      cluster.setPotential(cluster.getPotential() / (cluster.getArea()));
    }
    return cluster.getPotential();
  }

  private static updateClusterDirectPotential(element: GalerkinElement, potentialIncrement: number): void {
    if (element.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        if (element.getRegularSubElements()![i] instanceof GalerkinElement) {
          GatheringClusteredStrategy.updateClusterDirectPotential(
            element.getRegularSubElements()![i] as GalerkinElement,
            potentialIncrement,
          );
        }
      }
    }
    element.setDirectPotential(element.getDirectPotential() + (potentialIncrement));
    element.setPotential(element.getPotential() + (potentialIncrement));
  }

  public constructor() {
    super();
  }

  public override doGatheringIteration(scene: Scene, galerkinState: GalerkinState, backfaceCulling: boolean, epsilon: number): boolean {
    if (galerkinState.importanceDriven !== 0
      && (galerkinState.iterationNumber <= 1 || scene.isCameraChanged())) {
      Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        const patch = scene.patchList[i]!;
        const top = galerkinState.topLevelElement(patch);
        const potentialIncrement = scene.getDirectPotentials()!.get(patch.getFaceIndex()) - top.getDirectPotential();
        GatheringClusteredStrategy.updateClusterDirectPotential(top, potentialIncrement);
      }
      GatheringClusteredStrategy.updatePotential(galerkinState.topCluster as GalerkinElement);
      scene.acceptCameraChange();
    }

    process.stdout.write(`Galerkin (clustered) iteration ${galerkinState.iterationNumber}\n`);

    if (galerkinState.iterationNumber <= 1) {
      LinkingClusteredStrategy.createInitialLinks(
        galerkinState.topCluster as GalerkinElement,
        GalerkinRole.RECEIVER,
        galerkinState,
      );
    }

    const userErrorThreshold = galerkinState.relLinkErrorThreshold;
    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.PARALLEL_JACOBI) {
      HierarchicalRefinementStrategy.refineInteractionsInParallel(scene, galerkinState.topCluster as GalerkinElement, galerkinState, epsilon);
    }
    else {
      HierarchicalRefinementStrategy.refineInteractions(scene, galerkinState.topCluster as GalerkinElement, galerkinState, epsilon);
    }
    galerkinState.relLinkErrorThreshold = userErrorThreshold;

    GalerkinBasis.pushPullRadiance(galerkinState.topCluster, galerkinState, epsilon);

    if (galerkinState.importanceDriven !== 0) {
      GatheringStrategy.pushPullPotential(galerkinState.topCluster, 0.0, scene.getDirectPotentials()!);
    }

    galerkinState.ambientRadiance.clear();

    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      GalerkinRadianceMethod.recomputePatchColor(scene.patchList[i]!, scene.getFaceColors()!);
    }
    return false;
  }
}
