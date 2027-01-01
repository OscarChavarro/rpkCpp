/**
Non diffuse first shot
*/

import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import type { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { PatchRadiometry } from "../../environment/geometry/elements/PatchRadiometry";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { Scene } from "../../scene/Scene";
import type { FaceColorTable } from "../../environment/geometry/elements/FaceColorTable";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { Coefficientsmcrad } from "./Coefficientsmcrad";
import { LightSourceTable } from "./LightSourceTable";
import { Localline } from "./Localline";
import { Mcrad } from "./Mcrad";
import { McradP } from "./McradP";
import { StochasticRelaxation } from "./StochasticRelaxation";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class Nondiff {
  private static lights: LightSourceTable[] | null = null;
  private static numberOfLights = 0;
  private static numberOfSamples = 0;
  private static totalFlux = 0.0;

  // Scratch of nextLightSample: the sample and folding cells C++ keeps on the stack
  private static readonly sampleScratch: number[] = [0.0, 0.0, 0.0, 0.0];
  private static readonly u: number[] = [0.0];
  private static readonly v: number[] = [0.0];

  private constructor() {
  }

  public static makeLightSourceTable(scenePatches: ArrayList<Patch>, lightPatches: ArrayList<Patch>): void {
    Nondiff.totalFlux = 0.0;
    Nondiff.numberOfLights = lightPatches !== null ? lightPatches.size() : 0;
    Nondiff.lights = new Array<LightSourceTable>(Nondiff.numberOfLights);
    for (let i = 0; i < Nondiff.numberOfLights; i++) {
      Nondiff.lights[i] = new LightSourceTable();
    }

    for (let i = 0; lightPatches !== null && i < lightPatches.size(); i++) {
      const light = lightPatches.get(i)!;
      const emittedRadiance = PatchRadiometry.averageEmittance(light, 0x01 | 0x02 | 0x04);
      const flux = globalThis.Math.PI * light.getArea() * emittedRadiance.sumAbsComponents();
      Nondiff.totalFlux += flux;
      Nondiff.lights[i] = new LightSourceTable(light, flux);
    }

    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      const patch = scenePatches.get(i)!;
      Coefficientsmcrad.stochasticRadiosityClearCoefficients(McradP.getTopLevelPatchRad(patch), McradP.getTopLevelPatchBasis(patch));
      Coefficientsmcrad.stochasticRadiosityClearCoefficients(McradP.getTopLevelPatchUnShotRad(patch), McradP.getTopLevelPatchBasis(patch));
      Coefficientsmcrad.stochasticRadiosityClearCoefficients(McradP.getTopLevelPatchReceivedRad(patch), McradP.getTopLevelPatchBasis(patch));
      McradP.topLevelStochasticRadiosityElement(patch).sourceRad.clear();
    }
  }

  public static nextLightSample(patch: Patch, zeta: number[]): void {
    const xi = Nondiff.sampleScratch;
    const sampler4D = StochasticRelaxation.activeState().getSampler4D();
    sampler4D.sample4D(Number(BigInt.asUintN(32, McradP.topLevelStochasticRadiosityElement(patch).rayIndex)), xi);
    McradP.topLevelStochasticRadiosityElement(patch).rayIndex++;
    if (patch.numberOfVertices === 3) {
      const u = Nondiff.u;
      const v = Nondiff.v;
      u[0] = xi[0]!;
      v[0] = xi[1]!;
      sampler4D.foldSample(u, v);
      zeta[0] = u[0]!;
      zeta[1] = v[0]!;
    }
    else {
      zeta[0] = xi[0]!;
      zeta[1] = xi[1]!;
    }
    zeta[2] = xi[2]!;
    zeta[3] = xi[3]!;
  }

  public static sampleLightRay(
    patch: Patch,
    emittedRad: ColorRgbMutable,
    pointSelectionPdf: number[],
    dirSelectionPdf: number[],
    epsilon: number
  ): Ray {
    let ray = new Ray();
    do {
      const zeta = new Array<number>(4);
      const hit = new RpkRayHit();
      Nondiff.nextLightSample(patch, zeta);

      ray = ray.withOrigin(patch.uniformPoint(zeta[0]!, zeta[1]!) ?? ray.getOrigin());

      hit.init(patch, ray.getOrigin(), patch.getNormal(), patch.material);
      dirSelectionPdf[0] = 0.0;
      ray = ray.withDirection(new Vector3Dd(0.0, 0.0, 0.0));
      if (patch.material !== null && patch.material.hasEmission()) {
        const shadingPointOk = [false];
        const shadingPoint = hit.shadingPoint(shadingPointOk, epsilon);
        if (!shadingPointOk[0]) {
          continue;
        }
        const emittedRadiance: ColorRgb[] = [];
        ray = ray.withDirection(patch.material.emissionSample(shadingPoint, ScatteringComponent.ALL, zeta[2]!, zeta[3]!, emittedRadiance, dirSelectionPdf));
        emittedRad.set(emittedRadiance[0]!.getR(), emittedRadiance[0]!.getG(), emittedRadiance[0]!.getB());
      }
    } while (dirSelectionPdf[0] === 0.0);

    pointSelectionPdf[0] = 1.0 / patch.getArea();
    return ray;
  }

  public static sampleLight(sceneQuery: SceneQuery, sceneWorldSceneQueryWorkspace: SceneQueryWorkspace, light: LightSourceTable, lightSelectionPdf: number, epsilon: number): void {
    const rad = new ColorRgbMutable();
    const pointSelectionPdf = [0.0];
    const dirSelectionPdf = [0.0];
    const lightPatch = light.patch as Patch;
    const ray = Nondiff.sampleLightRay(lightPatch, rad, pointSelectionPdf, dirSelectionPdf, epsilon);
    const hitStore = new RpkRayHit();

    StochasticRelaxation.activeState().tracedRays++;
    const hit = Localline.mcrShootRay(sceneQuery, sceneWorldSceneQueryWorkspace, lightPatch, ray, hitStore, epsilon);
    if (hit !== null) {
      const hitPatch = hit.getPatch() as Patch;
      const topPatchRad = McradP.getTopLevelPatchRad(hitPatch)!;
      const topPatchUnShot = McradP.getTopLevelPatchUnShotRad(hitPatch)!;
      const pdf = lightSelectionPdf * pointSelectionPdf[0]! * dirSelectionPdf[0]!;
      const outCos = ray.getDirection().dotProduct(lightPatch.getNormal());
      const receivedRadiosity = new ColorRgbMutable();
      const rd = McradP.topLevelStochasticRadiosityElement(hitPatch).getRd();
      receivedRadiosity.scaledCopy(outCos / (globalThis.Math.PI * hitPatch.getArea() * pdf * Nondiff.numberOfSamples), rad);
      receivedRadiosity.selfScalarProduct(rd);
      topPatchRad[0]!.add(topPatchRad[0]!, receivedRadiosity);
      topPatchUnShot[0]!.add(topPatchUnShot[0]!, receivedRadiosity);
      McradP.topLevelStochasticRadiosityElement(hitPatch).sourceRad.add(
        McradP.topLevelStochasticRadiosityElement(hitPatch).sourceRad,
        receivedRadiosity
      );
    }
  }

  public static sampleLightSources(sceneQuery: SceneQuery, sceneWorldSceneQueryWorkspace: SceneQueryWorkspace, samplesCount: number, epsilon: number): void {
    let rnd = Rand48.drand48();
    let count = 0;
    let pCumulative = 0.0;
    Nondiff.numberOfSamples = samplesCount;
    process.stderr.write(`Shooting ${Nondiff.numberOfSamples} light rays `);
    const lights = Nondiff.lights as LightSourceTable[];
    for (let i = 0; i < Nondiff.numberOfLights; i++) {
      const p = lights[i]!.flux / Nondiff.totalFlux;
      const samplesThisLight =
        globalThis.Math.floor((pCumulative + p) * Nondiff.numberOfSamples + rnd) - count;

      for (let j = 0; j < samplesThisLight; j++) {
        Nondiff.sampleLight(sceneQuery, sceneWorldSceneQueryWorkspace, lights[i]!, p, epsilon);
      }

      pCumulative += p;
      count += samplesThisLight;
    }

    process.stderr.write("\n");
  }

  public static summarize(scenePatches: ArrayList<Patch>, faceColors: FaceColorTable): void {
    StochasticRelaxation.activeState().unShotFlux.clear();
    StochasticRelaxation.activeState().unShotYmp = 0.0;
    StochasticRelaxation.activeState().totalFlux.clear();
    StochasticRelaxation.activeState().totalYmp = 0.0;
    StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux.clear();
    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      const patch = scenePatches.get(i)!;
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
      StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux.addScaled(
        StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux,
        globalThis.Math.PI * patch.getArea() * (McradP.topLevelStochasticRadiosityElement(patch).importance -
          McradP.topLevelStochasticRadiosityElement(patch).sourceImportance),
        McradP.getTopLevelPatchUnShotRad(patch)![0]!
      );
      StochasticRelaxation.activeState().unShotYmp += patch.getArea() * globalThis.Math.abs(
        McradP.topLevelStochasticRadiosityElement(patch).unShotImportance
      );
      StochasticRelaxation.activeState().totalYmp += patch.getArea() * McradP.topLevelStochasticRadiosityElement(patch).importance;
      StochasticRelaxation.activeState().sourceYmp += patch.getArea() * McradP.topLevelStochasticRadiosityElement(patch).sourceImportance;
      Mcrad.monteCarloRadiosityPatchComputeNewColor(patch, faceColors);
    }
  }

  /**
Initial shooting pass handling non-diffuse light sources
*/
  public static doNonDiffuseFirstShot(
    scene: Scene,
    radianceMethod: RadianceMethod,
    epsilon: number
  ): void {
    void radianceMethod;

    const scenePatches = new ArrayList<Patch>();
    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      scenePatches.add(scene.patchList[i]!);
    }

    const lightPatches = new ArrayList<Patch>();
    for (let i = 0; scene.lightSourcePatchList !== null && i < scene.lightSourcePatchList.length; i++) {
      lightPatches.add(scene.lightSourcePatchList[i]!);
    }

    Nondiff.makeLightSourceTable(scenePatches, lightPatches);
    Nondiff.sampleLightSources(
      scene.getSceneQuery() as SceneQuery,
      scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
      StochasticRelaxation.activeState().initialLightSourceSamples * Nondiff.numberOfLights, epsilon
    );
    Nondiff.summarize(scenePatches, scene.getFaceColors()!);
    Nondiff.lights = null;
  }
}
