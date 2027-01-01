import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { SamplerConfig } from "../raytracing/SamplerConfig";
import { Importon } from "./Importon";
import { ImportanceMap } from "./ImportanceMap";
import { PhotonMap } from "./PhotonMap";
import { PhotonMapConfig } from "./PhotonMapConfig";
import { PhotonMapState } from "./PhotonMapState";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

/**
Importon tracing
*/
export class PhotonMapImportance {
  /**
Store a importon/poton. Some acceptance tests are performed first
**/
  private static hasDiffuseOrGlossy(node: SimpleRaytracingPathNode, epsilon: number): boolean {
    const material = node.hit.getPatch() !== null ? node.hit.getPatch()!.material : null;
    if (material !== null) {
      return !PhotonMap.zeroAlbedo(
        material,
        node.hit,
        ScatteringComponent.SCATTERING_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY, epsilon
      );
    }
    return false;
  }

  private static bounceDiffuseOrGlossy(node: SimpleRaytracingPathNode): boolean {
    const mask = ScatteringComponent.SCATTERING_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY;
    return (node.getUsedComponents() & mask) !== 0;
  }

  private static doImportanceStore(map: ImportanceMap, node: SimpleRaytracingPathNode, importance: ColorRgbMutable, epsilon: number): boolean {
    if (PhotonMapImportance.hasDiffuseOrGlossy(node, epsilon)) {
      const importanceF = importance.average();
      const potentialF = 1.0;
      const footprintF = 1.0;

      const importon = new Importon(node.hit.getPoint(), importanceF, potentialF, footprintF, node.getInDirF());

      return map.addPhoton(importon, node.hit.getNormal(), 0);
    }
    return false;
  }

  // Returns whether a valid potential path was returned.
  private static tracePotentialPath(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    photonMapState: PhotonMapState,
    photonMapConfig: PhotonMapConfig,
    epsilon: number
  ): boolean {
    let path = photonMapConfig.biPath.eyePath;
    const scfg: SamplerConfig = photonMapConfig.eyeConfig;

    // The C++ port passes drand48() twice as arguments and gcc evaluates
    // function arguments right to left: first draw is x2, second is x1.
    const eyeX2 = Rand48.drand48();
    const eyeX1 = Rand48.drand48();
    path = scfg.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, path, eyeX1, eyeX2, ScatteringComponent.SCATTERING_ALL, epsilon);
    if (path === null) {
      return false;
    }
    photonMapConfig.biPath.eyePath = path;

    const accImportance = new ColorRgbMutable();
    accImportance.setMonochrome(1.0);

    let factor = path.getGeometricFactor() / path.getPdfFromPrev();
    accImportance.scale(factor);

    let indirectImportance = false;

    path.ensureNext();
    let node = path.next() as SimpleRaytracingPathNode;

    let x1 = Rand48.drand48();
    let x2 = Rand48.drand48();


    while (
      scfg.traceNode(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        node,
        x1,
        x2,
        indirectImportance ? ScatteringComponent.SCATTERING_SPECULAR : ScatteringComponent.SCATTERING_ALL, epsilon
      ) !== null
    ) {
      const prev = node.previous() as SimpleRaytracingPathNode;

      const didDG = PhotonMapImportance.bounceDiffuseOrGlossy(prev);
      const tooClose = node.getGeometricFactor() > photonMapState.gThreshold;

      if (didDG && !tooClose) {
        indirectImportance = true;
      }

      accImportance.selfScalarProduct(prev.getBsdfEval());
      factor = node.getGeometricFactor() / node.getPdfFromPrev();
      accImportance.scale(factor);

      const imap = indirectImportance ? photonMapConfig.importanceMap : photonMapConfig.importanceCMap;
      if (imap !== null) {
        PhotonMapImportance.doImportanceStore(imap, node, accImportance, epsilon);
      }

      node.ensureNext();
      node = node.next() as SimpleRaytracingPathNode;
      x1 = Rand48.drand48();
      x2 = Rand48.drand48();
    }

    return true;
  }

  public static tracePotentialPaths(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    numberOfPaths: number,
    photonMapState: PhotonMapState,
    photonMapConfig: PhotonMapConfig,
    epsilon: number
  ): void {
    photonMapConfig.eyeConfig.maxDepth = 7;
    photonMapConfig.eyeConfig.minDepth = 3;

    for (let i = 0; i < numberOfPaths; i++) {
      PhotonMapImportance.tracePotentialPath(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        photonMapState,
        photonMapConfig, epsilon
      );
    }

    photonMapConfig.eyeConfig.maxDepth = 1;
    photonMapConfig.eyeConfig.minDepth = 1;
  }
}

