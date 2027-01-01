/**
Random walk generation
*/

import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { Coefficientsmcrad } from "./Coefficientsmcrad";
import { Localline } from "./Localline";
import { McradP } from "./McradP";
import { StochasticRaytracingPath } from "./StochasticRaytracingPath";
import { StochasticRaytracingPathNode } from "./StochasticRaytracingPathNode";
import { StochasticRelaxation } from "./StochasticRelaxation";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class Tracepath {
  private static birthProbability: ((patch: Patch) => number) | null = null;
  private static sumProbabilities = 0.0;

  // Scratch of tracePath: the sample C++ keeps on the stack
  private static readonly sampleScratch: number[] = [0.0, 0.0, 0.0, 0.0];

  private constructor() {
  }

  /**
Initialises numberOfNodes, nodes allocated to zero and 'nodes' to the nullptr pointer
*/
  private static initPath(path: StochasticRaytracingPath): void {
    path.numberOfNodes = 0;
    path.nodesAllocated = 0;
    path.nodes = null;
  }

  /**
Sets numberOfNodes to zero (forgets old path, but does not free the memory for the nodes
*/
  private static clearPath(path: StochasticRaytracingPath): void {
    path.numberOfNodes = 0;
  }

  /**
Adds a node to the path. Re-allocates more space for the nodes if necessary
*/
  private static pathAddNode(path: StochasticRaytracingPath, patch: Patch, prob: number, inPoint: Vector3Dd, outpoint: Vector3Dd): void {
    if (path.numberOfNodes >= path.nodesAllocated) {
      const newNodes = new Array<StochasticRaytracingPathNode>(path.nodesAllocated + 20);
      for (let i = 0; i < newNodes.length; i++) {
        newNodes[i] = new StochasticRaytracingPathNode();
      }
      if (path.nodesAllocated > 0 && path.nodes !== null) {
        for (let i = 0; i < path.numberOfNodes; i++) {
          const dst = newNodes[i]!;
          const src = path.nodes[i]!;
          dst.patch = src.patch;
          dst.probability = src.probability;
          dst.inPoint = src.inPoint;
          dst.outpoint = src.outpoint;
        }
      }
      path.nodes = newNodes;
      path.nodesAllocated += 20;
    }

    const node = path.nodes![path.numberOfNodes]!;
    node.patch = patch;
    node.probability = prob;
    node.inPoint = inPoint;
    node.outpoint = outpoint;
    path.numberOfNodes++;
  }

  /**
Disposes of the memory for storing path nodes
*/
  private static freePathNodes(path: StochasticRaytracingPath): void {
    path.nodes = null;
    path.nodesAllocated = 0;
  }

  /**
Path nodes are filled in 'path', 'path' itself is returned

Traces a random walk originating at 'origin', with birth stochasticJacobiProbability
'globalBirthProbability' (filled in as stochasticJacobiProbability of the origin node: source term
estimation is being suppressed --- survival stochasticJacobiProbability at the origin is
1). Survival stochasticJacobiProbability at other nodes than the origin is calculated by
'survivalProbabilityCallBack()', results are stored in 'path', which should be an
Path, previously initialised by initPath(). If required, photonMapTracePath()
allocates extra space for storing nodes calls to pathAddNode().
freePathNodes() should be called in order to dispose of this memory
when no longer needed
*/
  private static tracePath(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    origin: Patch,
    birthProb: number,
    survivalProbabilityCallBack: (patch: Patch) => number,
    path: StochasticRaytracingPath,
    epsilon: number
  ): StochasticRaytracingPath {
    const inPoint = new Vector3Dd(0.0, 0.0, 0.0);
    const outpoint = new Vector3Dd(0.0, 0.0, 0.0);
    let P = origin;
    let survivalProb: number;
    let ray: Ray;
    let hit: RpkRayHit | null;
    const hitStore = new RpkRayHit();

    StochasticRelaxation.activeState().tracedPaths++;
    Tracepath.clearPath(path);
    Tracepath.pathAddNode(path, origin, birthProb, inPoint, outpoint);
    do {
      StochasticRelaxation.activeState().tracedRays++;
      const xi = Tracepath.sampleScratch;
      StochasticRelaxation.activeState().getSampler4D().sample4D(Number(BigInt.asUintN(32, McradP.topLevelStochasticRadiosityElement(P).rayIndex)), xi);
      ray = Localline.mcrGenerateLocalLine(P, xi, epsilon);
      McradP.topLevelStochasticRadiosityElement(P).rayIndex++;
      if (path.numberOfNodes > 1 && StochasticRelaxation.activeState().continuousRandomWalk !== 0) {
        ray = ray.withOrigin(path.nodes![path.numberOfNodes - 1]!.inPoint);
      }
      path.nodes![path.numberOfNodes - 1]!.outpoint = ray.getOrigin();

      hit = Localline.mcrShootRay(sceneQuery, sceneWorldSceneQueryWorkspace, P, ray, hitStore, epsilon);
      if (hit === null) {
        break;
      }

      P = hit.getPatch()!;
      survivalProb = survivalProbabilityCallBack(P);
      Tracepath.pathAddNode(path, P, survivalProb, hit.getPoint(), outpoint);
    } while (Rand48.drand48() < survivalProb);

    return path;
  }

  private static patchNormalisedBirthProbability(patch: Patch): number {
    return Tracepath.birthProbability!(patch) / Tracepath.sumProbabilities;
  }

  /**
Traces 'numberOfPaths' paths with given birth probabilities
*/
  public static tracePaths(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    numberOfPaths: number,
    birthProbabilityCallBack: (patch: Patch) => number,
    survivalProbabilityCallBack: (patch: Patch) => number,
    scorePathCallBack: (path: StochasticRaytracingPath, numberOfPaths: number, birthProb: (patch: Patch) => number) => void,
    updateCallBack: (patch: Patch, w: number) => void,
    scenePatches: ArrayList<Patch>,
    epsilon: number
  ): void {
    let rnd: number;
    let pCumulative: number;
    let pathCount: number;
    const path = new StochasticRaytracingPath();

    StochasticRelaxation.activeState().prevTracedRays = StochasticRelaxation.activeState().tracedRays;
    Tracepath.birthProbability = birthProbabilityCallBack;

    Tracepath.sumProbabilities = 0.0;
    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      const patch = scenePatches.get(i)!;
      Tracepath.sumProbabilities += birthProbabilityCallBack(patch);
      Coefficientsmcrad.stochasticRadiosityClearCoefficients(McradP.getTopLevelPatchReceivedRad(patch), McradP.getTopLevelPatchBasis(patch));
    }
    if (Tracepath.sumProbabilities < epsilon) {
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "tracePaths", "No sources");
      return;
    }

    Tracepath.initPath(path);
    rnd = Rand48.drand48();
    pathCount = 0;
    pCumulative = 0.0;
    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      const patch = scenePatches.get(i)!;
      const p = birthProbabilityCallBack(patch) / Tracepath.sumProbabilities;
      const pathsThisPatch =
        globalThis.Math.floor((pCumulative + p) * numberOfPaths + rnd) - pathCount;
      for (let j = 0; j < pathsThisPatch; j++) {
        Tracepath.tracePath(sceneQuery, sceneWorldSceneQueryWorkspace, patch, p, survivalProbabilityCallBack, path, epsilon);
        scorePathCallBack(path, numberOfPaths, Tracepath.patchNormalisedBirthProbability);
      }
      pCumulative += p;
      pathCount += pathsThisPatch;
    }

    process.stderr.write("\n");
    Tracepath.freePathNodes(path);

    StochasticRelaxation.activeState().unShotFlux.clear();
    StochasticRelaxation.activeState().unShotYmp = 0.0;
    StochasticRelaxation.activeState().totalFlux.clear();
    StochasticRelaxation.activeState().totalYmp = 0.0;

    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      const patch = scenePatches.get(i)!;
      updateCallBack(patch, numberOfPaths / Tracepath.sumProbabilities);
      StochasticRelaxation.activeState().unShotFlux.addScaled(
        StochasticRelaxation.activeState().unShotFlux,
        globalThis.Math.PI * patch.getArea(),
        McradP.getTopLevelPatchUnShotRad(patch)![0]!
      );
      StochasticRelaxation.activeState().totalFlux.addScaled(
        StochasticRelaxation.activeState().totalFlux,
        globalThis.Math.PI * patch.getArea(),
        McradP.getTopLevelPatchRad(patch)![0]!
      );
    }
  }
}
