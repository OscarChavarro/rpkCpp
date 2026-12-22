import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { GalerkinBasis } from "../hierarchicalModel/GalerkinBasis";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinRole } from "../hierarchicalModel/GalerkinRole";
import { GalerkinShaftCullMode } from "../shaftCulling/GalerkinShaftCullMode";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { Interaction } from "../hierarchicalModel/Interaction";
import { Shaft } from "../shaftCulling/Shaft";
import { ConvexPolygon } from "../../scene/ConvexPolygon";
import { Scene } from "../../scene/Scene";
import type { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { ElementFlags } from "../../environment/geometry/elements/ElementFlags";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { FormFactorStrategy } from "../formFactors/FormFactorStrategy";

export class LinkingSimpleStrategy {
  private static createInitialLink(
    scene: Scene,
    galerkinState: GalerkinState,
    role: GalerkinRole,
    candidateList: Array<RpkGeometry[] | null>,
    topElement: GalerkinElement,
    topLevelBoundingBox: AxisAlignedBoundingBox,
    patch: Patch,
    epsilon: number,
  ): void {
    if (scene === null || galerkinState === null || candidateList === null || candidateList.length === 0
      || topElement === null || patch === null || topElement.getPatch() === null) {
      return;
    }

    if (!patch.facing(topElement.getPatch()!)) {
      return;
    }

    let receiverElement: GalerkinElement;
    let sourceElement: GalerkinElement;
    const topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
    if (topLevelElement === null) {
      return;
    }

    switch (role) {
      case GalerkinRole.SOURCE:
        receiverElement = topLevelElement;
        sourceElement = topElement;
        break;
      case GalerkinRole.RECEIVER:
        receiverElement = topElement;
        sourceElement = topLevelElement;
        break;
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "createInitialLink", "Impossible element role");
        return;
    }

    const oldCandidateList = candidateList[0];
    if ((galerkinState.exactVisibility !== 0
        || galerkinState.shaftCullMode === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING)
      && oldCandidateList !== null) {
      const shaft = new Shaft(scene.getFaceBounds()!);

      if (galerkinState.exactVisibility !== 0) {
        const receiverPolygon = new ConvexPolygon();
        const sourcePolygon = new ConvexPolygon();
        receiverElement.initPolygon(receiverPolygon);
        sourceElement.initPolygon(sourcePolygon);
        shaft.constructFromPolygonToPolygon(receiverPolygon, sourcePolygon, epsilon);
      }
      else {
        const boundingBox = scene.getFaceBounds()!.get(patch.getFaceIndex());
        shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox, epsilon);
      }

      shaft.setShaftOmit(topElement.getPatch());
      shaft.setShaftOmit(patch);
      const arr: RpkGeometry[] = [];
      shaft.doCulling(oldCandidateList ?? null, arr, galerkinState.shaftCullStrategy, epsilon);
      candidateList[0] = arr;

      if (shaft.isCut()) {
        Shaft.freeCandidateList(candidateList[0] ?? null);
        candidateList[0] = oldCandidateList ?? null;
        return;
      }
    }

    const link = Interaction.createWork(galerkinState);
    link.setReceiverElement(receiverElement);
    link.setSourceElement(sourceElement);

    link.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
    link.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());

    const isSceneGeometry = candidateList[0] === scene.geometryList;
    const isClusteredGeometry = candidateList[0] === scene.clusteredGeometryList;
    const geometryListReferences = candidateList[0];
    FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
      scene.getSceneQuery(),
      scene.getSceneQueryWorkspace(),
      galerkinState.formFactorWorkspace,
      geometryListReferences ?? null,
      isSceneGeometry,
      isClusteredGeometry,
      link,
      galerkinState, epsilon
    );

    if (galerkinState.exactVisibility !== 0
      || galerkinState.shaftCullMode === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING) {
      if (oldCandidateList !== candidateList[0]) {
        Shaft.freeCandidateList(candidateList[0] ?? null);
      }
      candidateList[0] = oldCandidateList ?? null;
    }

    if ((link.getVisibility() & 0xff) > 0) {
      const newLink = Interaction.interactionDuplicate(link);
      if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
        sourceElement.addInteraction(newLink);
      }
      else {
        receiverElement.addInteraction(newLink);
      }
    }
    Interaction.releaseWork(link);
  }

  private static geometryLink(
    scene: Scene,
    galerkinState: GalerkinState,
    role: GalerkinRole,
    candidateList: Array<RpkGeometry[] | null>,
    topElement: GalerkinElement,
    topLevelBoundingBox: AxisAlignedBoundingBox,
    geometry: RpkGeometry,
    epsilon: number,
  ): void {
    if (scene === null || galerkinState === null || candidateList === null || candidateList.length === 0
      || topElement === null || topElement.getPatch() === null || geometry === null) {
      return;
    }

    if (geometry.bounded
      && geometry.getBoundingBox().isBehindPlane(topElement.getPatch()!.getNormal(), topElement.getPatch()!.getPlaneConstant())) {
      return;
    }

    const oldCandidateList = candidateList[0];
    if (geometry.bounded && oldCandidateList !== null) {
      const shaft = new Shaft(scene.getFaceBounds()!);
      const boundingBox = geometry.getBoundingBox();
      shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox, epsilon);
      shaft.setShaftOmit(topElement.getPatch());
      const arr: RpkGeometry[] = [];
      shaft.doCulling(oldCandidateList ?? null, arr, galerkinState.shaftCullStrategy, epsilon);
      candidateList[0] = arr;
    }

    if (geometry.isCompound()) {
      const geometryList = RpkGeometry.primitiveListCopy(geometry);
      for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
        LinkingSimpleStrategy.geometryLink(
          scene,
          galerkinState,
          role,
          candidateList,
          topElement,
          topLevelBoundingBox,
          geometryList[i]!, epsilon
        );
      }
    }
    else {
      const patchList = RpkGeometry.patchListReference(geometry);
      for (let i = 0; patchList !== null && i < patchList.length; i++) {
        LinkingSimpleStrategy.createInitialLink(
          scene,
          galerkinState,
          role,
          candidateList,
          topElement,
          topLevelBoundingBox,
          patchList[i]!, epsilon
        );
      }
    }

    if (geometry.bounded && oldCandidateList !== null) {
      Shaft.freeCandidateList(candidateList[0] ?? null);
    }
    candidateList[0] = oldCandidateList ?? null;
  }

  public static createInitialLinks(
    scene: Scene,
    galerkinState: GalerkinState,
    role: GalerkinRole,
    topElement: GalerkinElement,
    epsilon: number,
  ): void {
    if (scene === null || galerkinState === null || topElement === null) {
      return;
    }

    if ((topElement.getFlags() & ElementFlags.IS_CLUSTER_MASK) !== 0) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
      return;
    }
    if (topElement.getPatch() === null) {
      return;
    }

    const topLevelBoundingBox = scene.getFaceBounds()!.get(topElement.getPatch()!.getFaceIndex());

    const candidateList: Array<RpkGeometry[] | null> = [scene.clusteredGeometryList];

    for (let i = 0; scene.geometryList !== null && i < scene.geometryList.length; i++) {
      LinkingSimpleStrategy.geometryLink(
        scene,
        galerkinState,
        role,
        candidateList,
        topElement,
        topLevelBoundingBox,
        scene.geometryList[i]!, epsilon
      );
    }
  }
}
