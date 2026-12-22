import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis";
import { GalerkinElement } from "./hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "./configuration/GalerkinIterationMethod";
import { GalerkinRadianceMethod } from "./GalerkinRadianceMethod";
import { GalerkinRole } from "./hierarchicalModel/GalerkinRole";
import { GalerkinState } from "./hierarchicalModel/GalerkinState";
import { Potential } from "../render/Potential";
import type { DirectPotentialTable } from "../scene/DirectPotentialTable";
import type { FaceColorTable } from "../environment/geometry/elements/FaceColorTable";
import { Scene } from "../scene/Scene";
import { ElementFlags } from "../environment/geometry/elements/ElementFlags";
import { Patch } from "../environment/geometry/elements/Patch";
import { GatheringStrategy } from "./GatheringStrategy";
import { HierarchicalRefinementStrategy } from "./refinement/HierarchicalRefinementStrategy";
import { LinkingSimpleStrategy } from "./linking/LinkingSimpleStrategy";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class GatheringSimpleStrategy extends GatheringStrategy {
  private static patchUpdatePotential(patch: Patch, directPotentials: DirectPotentialTable, galerkinState: GalerkinState): void {
    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    GatheringStrategy.pushPullPotential(topLevelElement, 0.0, directPotentials);
  }

  /**
  Converts the accumulated received radiance into exitant radiance, making the
  hierarchical representation consistent and computes a new color for the patch
  */
  private static patchUpdateRadiance(patch: Patch, galerkinState: GalerkinState, faceColors: FaceColorTable, epsilon: number): void {
    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);
    GalerkinRadianceMethod.recomputePatchColor(patch, faceColors);
  }

  private static patchLazyCreateInteractions(
    scene: Scene,
    patch: Patch,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    if (topLevelElement === null) {
      return;
    }

    if (!(topLevelElement.getRadiance() as NonNullable<GalerkinElement["radiance"]>)[0]!.isBlack()
      && (topLevelElement.getFlags() & ElementFlags.INTERACTIONS_CREATED_MASK) === 0) {
      LinkingSimpleStrategy.createInitialLinks(
        scene,
        galerkinState,
        GalerkinRole.SOURCE,
        topLevelElement, epsilon
      );
      topLevelElement.setFlags(topLevelElement.getFlags() | (ElementFlags.INTERACTIONS_CREATED_MASK));
    }
  }

  private static patchGather(
    patch: Patch,
    scene: Scene,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    if (topLevelElement === null) {
      return;
    }

    if (galerkinState.importanceDriven !== 0
      && topLevelElement.getPotential() < scene.getDirectPotentials()!.getMaximumPotential() * epsilon) {
      return;
    }

    if ((galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL
        || galerkinState.lazyLinking === 0
        || galerkinState.importanceDriven !== 0)
      && (topLevelElement.getFlags() & ElementFlags.INTERACTIONS_CREATED_MASK) === 0) {
      LinkingSimpleStrategy.createInitialLinks(
        scene,
        galerkinState,
        GalerkinRole.RECEIVER,
        topLevelElement, epsilon
      );
      topLevelElement.setFlags(topLevelElement.getFlags() | (ElementFlags.INTERACTIONS_CREATED_MASK));
    }

    HierarchicalRefinementStrategy.refineInteractions(scene, topLevelElement, galerkinState, epsilon);

    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL) {
      GatheringSimpleStrategy.patchUpdateRadiance(patch, galerkinState, scene.getFaceColors()!, epsilon);
    }
  }

  public constructor() {
    super();
  }

  public override doGatheringIteration(scene: Scene, galerkinState: GalerkinState, backfaceCulling: boolean, epsilon: number): boolean {
    if (galerkinState.importanceDriven !== 0
      && (galerkinState.iterationNumber <= 1 || scene.isCameraChanged())) {
      Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
      scene.acceptCameraChange();
    }

    if (galerkinState.galerkinIterationMethod !== GalerkinIterationMethod.GAUSS_SEIDEL
      && galerkinState.lazyLinking !== 0
      && galerkinState.importanceDriven === 0) {
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        GatheringSimpleStrategy.patchLazyCreateInteractions(scene, scene.patchList[i]!, galerkinState, epsilon);
      }
    }

    galerkinState.ambientRadiance.clear();

    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      GatheringSimpleStrategy.patchGather(scene.patchList[i]!, scene, galerkinState, epsilon);
    }

    if (galerkinState.isJacobi()) {
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        GatheringSimpleStrategy.patchUpdateRadiance(scene.patchList[i]!, galerkinState, scene.getFaceColors()!, epsilon);
      }
    }

    if (galerkinState.importanceDriven !== 0) {
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        GatheringSimpleStrategy.patchUpdatePotential(scene.patchList[i]!, scene.getDirectPotentials()!, galerkinState);
      }
    }

    return false;
  }
}
