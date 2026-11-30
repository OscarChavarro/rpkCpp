import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { RendererConfiguration } from "../../material/RendererConfiguration";
import { Statistics } from "../../common/statistics/Statistics";
import { GalerkinBasis } from "../GalerkinBasis";
import { GalerkinElement } from "../GalerkinElement";
import { GalerkinRadianceMethod } from "../GalerkinRadianceMethod";
import { GalerkinRole } from "../GalerkinRole";
import { GalerkinState } from "../GalerkinState";
import { Potential } from "../../render/Potential";
import type { DirectPotentialTable } from "../../scene/DirectPotentialTable";
import { Scene } from "../../scene/Scene";
import { Element } from "../../environment/geometry/elements/Element";
import { ElementFlags } from "../../environment/geometry/elements/ElementFlags";
import { Patch } from "../../environment/geometry/elements/Patch";
import { HierarchicalRefinementStrategy } from "./HierarchicalRefinementStrategy";
import { LinkingClusteredStrategy } from "./LinkingClusteredStrategy";
import { LinkingSimpleStrategy } from "./LinkingSimpleStrategy";

export class ShootingStrategy {
  private static galerkinGetPotential(galerkinState: GalerkinState, patch: Patch): number {
    return (patch !== null && galerkinState.boundElement(patch) instanceof GalerkinElement)
      ? galerkinState.topLevelElement(patch).getPotential() : 0.0;
  }

  private static galerkinGetUnShotPotential(galerkinState: GalerkinState, patch: Patch): number {
    return (patch !== null && galerkinState.boundElement(patch) instanceof GalerkinElement)
      ? galerkinState.topLevelElement(patch).getUnShotPotential() : 0.0;
  }

  /**
  Returns the patch with highest un-shot power, weighted with indirect
  importance if importance-driven (see Bekaert & Willems, "Importance-driven
  Progressive refinement radiosity", EGRW'95, Dublin).
  */
  private static chooseRadianceShootingPatch(scenePatches: Patch[] | null, directPotentials: DirectPotentialTable, galerkinState: GalerkinState): Patch | null {
    let shootingPatch: Patch | null = null;
    let potentialShootingPatch: Patch | null = null;
    let maximumPower = 0.0;
    let maximumPowerImportance = 0.0;

    for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
      const patch = scenePatches[i]!;
      const power = globalThis.Math.PI * patch.getArea() * galerkinState.topLevelElement(patch).getUnShotRadiance()![0]!.sumAbsComponents();
      if (power > maximumPower) {
        shootingPatch = patch;
        maximumPower = power;
      }

      if (galerkinState.importanceDriven !== 0) {
        const powerImportance = (ShootingStrategy.galerkinGetPotential(galerkinState, patch) - directPotentials.get(patch.getFaceIndex())) * power;
        if (powerImportance > maximumPowerImportance) {
          potentialShootingPatch = patch;
          maximumPowerImportance = powerImportance;
        }
      }
    }

    if (galerkinState.importanceDriven !== 0 && potentialShootingPatch !== null) {
      return potentialShootingPatch;
    }
    return shootingPatch;
  }

  private static clearUnShotRadianceAndPotential(elem: GalerkinElement): void {
    if (elem === null) {
      return;
    }

    if (elem.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        const child = elem.getRegularSubElements()![i]!;
        if (child instanceof GalerkinElement) {
          ShootingStrategy.clearUnShotRadianceAndPotential(child as GalerkinElement);
        }
      }
    }

    for (let i = 0; elem.getIrregularSubElements() !== null && i < elem.getIrregularSubElements()!.length; i++) {
      const child = elem.getIrregularSubElements()![i]!;
      if (child instanceof GalerkinElement) {
        ShootingStrategy.clearUnShotRadianceAndPotential(child as GalerkinElement);
      }
    }

    ColorRgbMutable.arrayClear(elem.getUnShotRadiance() as ColorRgbMutable[], elem.getBasisSize());
    elem.setUnShotPotential(0.0);
  }

  private static patchPropagateUnShotRadianceAndPotential(
    scene: Scene,
    patch: Patch,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    if (scene === null || patch === null || galerkinState === null) {
      return;
    }

    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    if (topLevelElement === null) {
      return;
    }

    if ((topLevelElement.getFlags() & ElementFlags.INTERACTIONS_CREATED_MASK) === 0) {
      if (galerkinState.clustered !== 0) {
        LinkingClusteredStrategy.createInitialLinks(topLevelElement, GalerkinRole.SOURCE, galerkinState);
      }
      else {
        LinkingSimpleStrategy.createInitialLinks(
          scene,
          galerkinState,
          GalerkinRole.SOURCE,
          topLevelElement, epsilon
        );
      }
      topLevelElement.setFlags(topLevelElement.getFlags() | (ElementFlags.INTERACTIONS_CREATED_MASK));
    }

    HierarchicalRefinementStrategy.refineInteractions(scene, topLevelElement, galerkinState, epsilon);

    ShootingStrategy.clearUnShotRadianceAndPotential(topLevelElement);
  }

  private static shootingPushPullPotential(element: GalerkinElement, down: number): number {
    if (element === null) {
      return 0.0;
    }

    if (element.getArea() !== 0.0) {
      down += element.getReceivedPotential() / element.getArea();
    }
    element.setReceivedPotential(0.0);

    let up = 0.0;

    if (element.getRegularSubElements() === null
      && (element.getIrregularSubElements() === null || element.getIrregularSubElements()!.length === 0)) {
      up = down;
    }

    if (element.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        const child = element.getRegularSubElements()![i]!;
        if (child instanceof GalerkinElement) {
          up += 0.25 * ShootingStrategy.shootingPushPullPotential(child as GalerkinElement, down);
        }
      }
    }

    if (element.getIrregularSubElements() !== null) {
      for (let j = 0; j < element.getIrregularSubElements()!.length; j++) {
        const child = element.getIrregularSubElements()![j]!;
        if (!(child instanceof GalerkinElement)) {
          continue;
        }
        const subElement = child as GalerkinElement;
        if (!element.isCluster()) {
          down = 0.0;
        }
        if (element.getArea() !== 0.0) {
          up += subElement.getArea() / element.getArea() * ShootingStrategy.shootingPushPullPotential(subElement, down);
        }
      }
    }

    element.setPotential(element.getPotential() + (up));
    element.setUnShotPotential(element.getUnShotPotential() + (up));
    return up;
  }

  private static patchUpdateRadianceAndPotential(patch: Patch, galerkinState: GalerkinState, epsilon: number): void {
    if (patch === null || galerkinState === null) {
      return;
    }

    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    if (topLevelElement === null) {
      return;
    }

    if (galerkinState.importanceDriven !== 0) {
      ShootingStrategy.shootingPushPullPotential(topLevelElement, 0.0);
    }
    GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);

    galerkinState.ambientRadiance.addScaled(
      galerkinState.ambientRadiance,
      patch.getArea(),
      galerkinState.topLevelElement(patch).getUnShotRadiance()![0]!,
    );
  }

  private static doPropagate(scene: Scene, shootingPatch: Patch, galerkinState: GalerkinState, epsilon: number): void {
    if (scene === null || galerkinState === null || shootingPatch === null) {
      return;
    }

    ShootingStrategy.patchPropagateUnShotRadianceAndPotential(scene, shootingPatch, galerkinState, epsilon);

    if (galerkinState.clustered !== 0) {
      if (galerkinState.importanceDriven !== 0) {
        ShootingStrategy.shootingPushPullPotential(galerkinState.topCluster as GalerkinElement, 0.0);
      }
      GalerkinBasis.pushPullRadiance(galerkinState.topCluster, galerkinState, epsilon);
      const ambient = galerkinState.topCluster!.getUnShotRadiance()![0]!;
      galerkinState.ambientRadiance.set(ambient.r, ambient.g, ambient.b);
    }
    else {
      galerkinState.ambientRadiance.clear();
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        ShootingStrategy.patchUpdateRadianceAndPotential(scene.patchList[i]!, galerkinState, epsilon);
      }
      galerkinState.ambientRadiance.scale(1.0 / Statistics.instance().radiance.totalArea);
    }

    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      GalerkinRadianceMethod.recomputePatchColor(scene.patchList[i]!, scene.getFaceColors()!);
    }
  }

  private static propagateRadiance(scene: Scene, galerkinState: GalerkinState, epsilon: number): boolean {
    const shootingPatch = ShootingStrategy.chooseRadianceShootingPatch(scene.patchList, scene.getDirectPotentials()!, galerkinState);
    if (shootingPatch === null) {
      return true;
    }

    ShootingStrategy.doPropagate(scene, shootingPatch, galerkinState, epsilon);
    return false;
  }

  private static clusterUpdatePotential(clusterElement: GalerkinElement): void {
    if (clusterElement === null || !clusterElement.isCluster()) {
      return;
    }

    clusterElement.setPotential(0.0);
    clusterElement.setUnShotPotential(0.0);
    for (let i = 0; clusterElement.getIrregularSubElements() !== null
      && i < clusterElement.getIrregularSubElements()!.length; i++) {
      const child = clusterElement.getIrregularSubElements()![i]!;
      if (!(child instanceof GalerkinElement)) {
        continue;
      }
      const subCluster = child as GalerkinElement;
      ShootingStrategy.clusterUpdatePotential(subCluster);
      clusterElement.setPotential(clusterElement.getPotential() + (subCluster.getArea() * subCluster.getPotential()));
      clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() + (subCluster.getArea() * subCluster.getUnShotPotential()));
    }
    if (clusterElement.getArea() !== 0.0) {
      clusterElement.setPotential(clusterElement.getPotential() / (clusterElement.getArea()));
      clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() / (clusterElement.getArea()));
    }
  }

  private static choosePotentialShootingPatch(scenePatches: Patch[] | null, galerkinState: GalerkinState): Patch | null {
    let maximumImportance = 0.0;
    let shootingPatch: Patch | null = null;

    for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
      const patch = scenePatches[i]!;
      if (patch === null) {
        continue;
      }
      const importance = patch.getArea() * globalThis.Math.abs(ShootingStrategy.galerkinGetUnShotPotential(galerkinState, patch));
      if (importance > maximumImportance) {
        shootingPatch = patch;
        maximumImportance = importance;
      }
    }

    return shootingPatch;
  }

  private static propagatePotential(scene: Scene, galerkinState: GalerkinState, epsilon: number): void {
    const shootingPatch = ShootingStrategy.choosePotentialShootingPatch(scene.patchList, galerkinState);
    if (shootingPatch !== null) {
      ShootingStrategy.doPropagate(scene, shootingPatch, galerkinState, epsilon);
    }
    else {
      process.stderr.write("No patches with un-shot potential??\n");
    }
  }

  private static shootingUpdateDirectPotential(galerkinElement: GalerkinElement, potentialIncrement: number): void {
    if (galerkinElement === null) {
      return;
    }

    if (galerkinElement.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        const child = galerkinElement.getRegularSubElements()![i]!;
        if (child instanceof GalerkinElement) {
          ShootingStrategy.shootingUpdateDirectPotential(child as GalerkinElement, potentialIncrement);
        }
      }
    }
    galerkinElement.setDirectPotential(galerkinElement.getDirectPotential() + (potentialIncrement));
    galerkinElement.setPotential(galerkinElement.getPotential() + (potentialIncrement));
    galerkinElement.setUnShotPotential(galerkinElement.getUnShotPotential() + (potentialIncrement));
  }

  public static doShootingStep(scene: Scene, galerkinState: GalerkinState, renderOptions: RendererConfiguration, epsilon: number): boolean {
    if (galerkinState.importanceDriven !== 0) {
      if (galerkinState.iterationNumber <= 1 || (scene.camera as NonNullable<Scene["camera"]>).changed !== 0) {
        Potential.updateDirectPotential(scene, renderOptions, epsilon);
        for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
          const patch = scene.patchList[i]!;
          const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
          if (topLevelElement === null) {
            continue;
          }
          const potentialIncrement = scene.getDirectPotentials()!.get(patch.getFaceIndex()) - topLevelElement.getDirectPotential();
          ShootingStrategy.shootingUpdateDirectPotential(topLevelElement, potentialIncrement);
        }
        (scene.camera as NonNullable<Scene["camera"]>).changed = 0;
        if (galerkinState.clustered !== 0) {
          ShootingStrategy.clusterUpdatePotential(galerkinState.topCluster as GalerkinElement);
        }
      }
      ShootingStrategy.propagatePotential(scene, galerkinState, epsilon);
    }
    return ShootingStrategy.propagateRadiance(scene, galerkinState, epsilon);
  }
}
