/**
Monte Carlo radiosity
*/

import { String as JavaString } from "@vitral/base/java/lang/String";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { PatchRadiometry } from "../../environment/geometry/elements/PatchRadiometry";
import { Potential } from "../../render/Potential";
import { Scene } from "../../scene/Scene";
import type { FaceColorTable } from "../../environment/geometry/elements/FaceColorTable";
import type { FaceVisibilityTable } from "../../scene/FaceVisibilityTable";
import { RpkElement } from "../../environment/geometry/elements/RpkElement";
import { ElementTypes } from "../../environment/geometry/elements/ElementTypes";
import { RpkGeometry } from "../../environment/geometry/patchHierarchy/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { RpkVertex } from "../../environment/geometry/elements/RpkVertex";
import { Basismcrad } from "./Basismcrad";
import { Coefficientsmcrad } from "./Coefficientsmcrad";
import { ElementHierarchyState } from "./ElementHierarchyState";
import { Hierarchy } from "./Hierarchy";
import { McradP } from "./McradP";
import { RandomWalkEstimatorKind } from "./RandomWalkEstimatorKind";
import { RandomWalkEstimatorType } from "./RandomWalkEstimatorType";
import { Sample4d } from "./Sample4d";
import { Sampler4DSequence } from "./Sampler4DSequence";
import { StochasticRadiosityElement } from "./StochasticRadiosityElement";
import { StochasticRelaxation } from "./StochasticRelaxation";
import { StochasticRaytracingApproximation } from "./StochasticRaytracingApproximation";
import { WhatToShow } from "./WhatToShow";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

/**
Common routines for stochastic relaxation and random walks
*/
export class Mcrad {
  private constructor() {
  }

  public static monteCarloRadiosityDefaults(): void {
    StochasticRelaxation.activeState().inited = 0;
    StochasticRelaxation.activeState().rayUnitsPerIt = 10;
    StochasticRelaxation.activeState().bidirectionalTransfers = 0;
    StochasticRelaxation.activeState().constantControlVariate = 0;
    StochasticRelaxation.activeState().controlRadiance.clear();
    StochasticRelaxation.activeState().indirectOnly = 0;
    StochasticRelaxation.activeState().sequence = Sampler4DSequence.NIEDERREITER;
    StochasticRelaxation.activeState().approximationOrderType = StochasticRaytracingApproximation.CONSTANT;
    StochasticRelaxation.activeState().importanceDriven = 0;
    StochasticRelaxation.activeState().radianceDriven = 1;
    StochasticRelaxation.activeState().importanceUpdated = 0;
    StochasticRelaxation.activeState().importanceUpdatedFromScratch = 0;
    StochasticRelaxation.activeState().continuousRandomWalk = 0;
    StochasticRelaxation.activeState().randomWalkEstimatorType = RandomWalkEstimatorType.RW_SHOOTING;
    StochasticRelaxation.activeState().randomWalkEstimatorKind = RandomWalkEstimatorKind.RW_COLLISION;
    StochasticRelaxation.activeState().randomWalkNumLast = 1;
    StochasticRelaxation.activeState().weightedSampling = 0;
    StochasticRelaxation.activeState().discardIncremental = 0;
    StochasticRelaxation.activeState().incrementalUsesImportance = 0;
    StochasticRelaxation.activeState().naiveMerging = 0;
    StochasticRelaxation.activeState().show = WhatToShow.SHOW_TOTAL_RADIANCE;
    StochasticRelaxation.activeState().doNonDiffuseFirstShot = 0;
    StochasticRelaxation.activeState().initialLightSourceSamples = 1000;

    Hierarchy.elementHierarchyDefaults();
    Basismcrad.monteCarloRadiosityInitBasis();
  }

  /**
For counting how much CPU time was used for the computations
*/
  public static monteCarloRadiosityUpdateCpuSecs(): void {
    const t = Number(process.hrtime.bigint());
    StochasticRelaxation.activeState().cpuSeconds +=
      (t - StochasticRelaxation.activeState().lastClock) / 1_000_000_000.0;
    StochasticRelaxation.activeState().lastClock = t;
  }

  public static monteCarloRadiosityCreatePatchData(patch: Patch): RpkElement {
    return StochasticRadiosityElement.stochasticRadiosityElementCreateFromPatch(patch);
  }

  public static monteCarloRadiosityDestroyPatchData(patch: Patch): void {
    // Elements are bound once the method has been initialized
    if (ElementHierarchyState.activeState().getRadianceElements() !== null) {
      const element = McradP.topLevelStochasticRadiosityElement(patch);
      if (element !== null && element !== undefined) {
        StochasticRadiosityElement.stochasticRadiosityElementDestroy(element);
      }
    }
  }

  /**
Compute new color for the patch: fine if no hierarchical refinement is used, e.g.
in the current random walk radiosity implementation
*/
  public static monteCarloRadiosityPatchComputeNewColor(patch: Patch, faceColors: FaceColorTable): void {
    faceColors.set(patch.getFaceIndex(), StochasticRadiosityElement.stochasticRadiosityElementColor(McradP.topLevelStochasticRadiosityElement(patch)));
    patch.computeVertexColors(faceColors);
  }

  /**
Initializes the computations for the current scene (if any): initialisations
are delayed to just before the first iteration step, see ReInit() below
*/
  public static monteCarloRadiosityInit(): void {
    StochasticRelaxation.activeState().inited = 0;
  }

  /**
Initialises patch data
*/
  private static monteCarloRadiosityInitPatch(patch: Patch): void {
    const Ed = McradP.topLevelStochasticRadiosityElement(patch).getEd();
    const patchRad = McradP.getTopLevelPatchRad(patch);
    const patchUnShotRad = McradP.getTopLevelPatchUnShotRad(patch);
    const patchReceivedRad = McradP.getTopLevelPatchReceivedRad(patch);

    Coefficientsmcrad.reAllocCoefficients(McradP.topLevelStochasticRadiosityElement(patch));
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(patchRad, McradP.getTopLevelPatchBasis(patch));
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(patchUnShotRad, McradP.getTopLevelPatchBasis(patch));
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(patchReceivedRad, McradP.getTopLevelPatchBasis(patch));

    patchRad![0] = new ColorRgbMutable(Ed.getRed(), Ed.getGreen(), Ed.getBlue());
    patchUnShotRad![0] = new ColorRgbMutable(Ed.getRed(), Ed.getGreen(), Ed.getBlue());
    McradP.topLevelStochasticRadiosityElement(patch).sourceRad = new ColorRgbMutable(Ed.getRed(), Ed.getGreen(), Ed.getBlue());
    patchReceivedRad![0]!.clear();

    McradP.topLevelStochasticRadiosityElement(patch).rayIndex = BigInt(patch.id * 11);
    McradP.topLevelStochasticRadiosityElement(patch).quality = 0.0;
    McradP.topLevelStochasticRadiosityElement(patch).numberOfGatheredSamples = 0;
    McradP.topLevelStochasticRadiosityElement(patch).importance = 0.0;
    McradP.topLevelStochasticRadiosityElement(patch).unShotImportance = 0.0;
    McradP.topLevelStochasticRadiosityElement(patch).receivedImportance = 0.0;
    McradP.topLevelStochasticRadiosityElement(patch).sourceImportance = 0.0;
  }

  /**
Routines below update/re-initialise importance after a viewing change
*/
  private static monteCarloRadiosityPullImportances(element: RpkElement): void {
    const child = element as StochasticRadiosityElement;
    const parent = child.getParent() as StochasticRadiosityElement;
    const scale = child.getArea() / parent.getArea();
    parent.importance += scale * child.importance;
    parent.sourceImportance += scale * child.sourceImportance;
    parent.unShotImportance += scale * child.unShotImportance;
  }

  private static monteCarloRadiosityAccumulateImportances(elem: StochasticRadiosityElement): void {
    StochasticRelaxation.activeState().totalYmp += elem.getArea() * elem.importance;
    StochasticRelaxation.activeState().sourceYmp += elem.getArea() * elem.sourceImportance;
    StochasticRelaxation.activeState().unShotYmp += elem.getArea() * globalThis.Math.abs(elem.unShotImportance);
  }

  /**
RpkElement.traverseAllChildren, passing the face visibility along. Returns
false for a leaf element.
*/
  private static monteCarloRadiosityVisitChildren(
    element: RpkElement,
    visit: (element: RpkElement, faceVisibility: FaceVisibilityTable) => void,
    faceVisibility: FaceVisibilityTable
  ): boolean {
    if (element.isCluster()) {
      for (let i = 0; element.getIrregularSubElements() !== null && i < element.getIrregularSubElements()!.length; i++) {
        visit(element.getIrregularSubElements()![i]!, faceVisibility);
      }
      return true;
    }
    if (element.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        if (element.getRegularSubElements()![i] !== null && element.getRegularSubElements()![i] !== undefined) {
          visit(element.getRegularSubElements()![i]!, faceVisibility);
        }
      }
      return true;
    }
    return false;
  }

  /**
Update importance in the element hierarchy starting with the top cluster
*/
  private static monteCarloRadiosityUpdateImportance(element: RpkElement, faceVisibility: FaceVisibilityTable): void {
    const stochasticRadiosityElement = element as StochasticRadiosityElement;

    if (stochasticRadiosityElement === null) {
      return;
    }

    if (!Mcrad.monteCarloRadiosityVisitChildren(stochasticRadiosityElement, Mcrad.monteCarloRadiosityUpdateImportance, faceVisibility)) {
      // Leaf element
      const deltaImp = ((faceVisibility.isVisible(stochasticRadiosityElement.patch!.getFaceIndex()) ? 1.0 : 0.0)
        - stochasticRadiosityElement.sourceImportance);
      stochasticRadiosityElement.importance += deltaImp;
      stochasticRadiosityElement.sourceImportance += deltaImp;
      stochasticRadiosityElement.unShotImportance += deltaImp;
      Mcrad.monteCarloRadiosityAccumulateImportances(stochasticRadiosityElement);
    }
    else {
      // Not a leaf element: clear & pull importance
      stochasticRadiosityElement.importance = 0.0;
      stochasticRadiosityElement.sourceImportance = 0.0;
      stochasticRadiosityElement.unShotImportance = 0.0;
      stochasticRadiosityElement.traverseAllChildren((child) => Mcrad.monteCarloRadiosityPullImportances(child));
    }
  }

  /**
Re-init importance in the element hierarchy starting with the top cluster
*/
  private static monteCarloRadiosityReInitImportance(element: RpkElement, faceVisibility: FaceVisibilityTable): void {
    const stochasticRadiosityElement = element as StochasticRadiosityElement;

    if (stochasticRadiosityElement === null) {
      return;
    }

    if (!Mcrad.monteCarloRadiosityVisitChildren(stochasticRadiosityElement, Mcrad.monteCarloRadiosityReInitImportance, faceVisibility)) {
      // Leaf element
      stochasticRadiosityElement.importance = faceVisibility.isVisible(stochasticRadiosityElement.patch!.getFaceIndex()) ? 1.0 : 0.0;
      stochasticRadiosityElement.sourceImportance = stochasticRadiosityElement.importance;
      stochasticRadiosityElement.unShotImportance = stochasticRadiosityElement.importance;
      Mcrad.monteCarloRadiosityAccumulateImportances(stochasticRadiosityElement);
    }
    else {
      // Not a leaf element: clear & pull importance
      stochasticRadiosityElement.importance = 0.0;
      stochasticRadiosityElement.sourceImportance = 0.0;
      stochasticRadiosityElement.unShotImportance = 0.0;
      stochasticRadiosityElement.traverseAllChildren((child) => Mcrad.monteCarloRadiosityPullImportances(child));
    }
  }


  public static monteCarloRadiosityUpdateViewImportance(scene: Scene, backfaceCulling: boolean, epsilon: number): void {
    process.stderr.write("Updating direct visibility ... \n");

    Potential.updateDirectVisibility(scene, backfaceCulling, epsilon);

    StochasticRelaxation.activeState().sourceYmp = 0.0;
    StochasticRelaxation.activeState().unShotYmp = 0.0;
    StochasticRelaxation.activeState().totalYmp = 0.0;
    Mcrad.monteCarloRadiosityUpdateImportance(ElementHierarchyState.activeState().topCluster as RpkElement, scene.getFaceVisibility()!);

    if (StochasticRelaxation.activeState().unShotYmp < StochasticRelaxation.activeState().sourceYmp) {
      process.stderr.write("Importance will be recomputed incrementally.\n");
      StochasticRelaxation.activeState().importanceUpdatedFromScratch = 0;
    }
    else {
      process.stderr.write("Importance will be recomputed from scratch.\n");
      StochasticRelaxation.activeState().importanceUpdatedFromScratch = 1;

      StochasticRelaxation.activeState().sourceYmp = 0.0;
      StochasticRelaxation.activeState().unShotYmp = 0.0;
      StochasticRelaxation.activeState().totalYmp = 0.0;
      Mcrad.monteCarloRadiosityReInitImportance(ElementHierarchyState.activeState().topCluster as RpkElement, scene.getFaceVisibility()!);
    }

    scene.acceptCameraChange(); // Indicate that direct importance has been computed for this view already
    StochasticRelaxation.activeState().importanceTracedRays = 0;
    StochasticRelaxation.activeState().importanceUpdated = 1;
  }

  /**
Computes max_i (A_T/A_i): the ratio of the total area over the minimal patch
area in the scene, ignoring the 10% area occupied by the smallest patches
*/
  private static monteCarloRadiosityDetermineAreaFraction(
    scenePatches: ArrayList<Patch>,
    sceneGeometries: ArrayList<RpkGeometry>
  ): number {
    const numberOfPatchIds = Patch.getNextId();

    if (sceneGeometries === null || sceneGeometries.size() === 0) {
      return 100;
    }

    const areas = new Array<number>(numberOfPatchIds).fill(0.0);
    for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
      const patch = scenePatches.get(i);
      areas[patch.id] = patch.getArea();
    }

    areas.sort((a, b) => a - b);

    let i = 0;
    let cumulative = 0.0;
    for (i = numberOfPatchIds - 1; i >= 0 && cumulative < StochasticRelaxation.activeState().getSceneRadiometry().getTotalArea() * 0.1; i--) {
      cumulative += areas[i]!;
    }
    const areaFrac = (i >= 0 && areas[i]! > 0.0)
      ? StochasticRelaxation.activeState().getSceneRadiometry().getTotalArea() / areas[i]!
      : (scenePatches !== null ? scenePatches.size() : 0);

    return areaFrac;
  }

  /**
Determines elementary ray power for the initial incremental iterations
*/
  private static monteCarloRadiosityDetermineInitialNrRays(
    scenePatches: ArrayList<Patch>,
    sceneGeometries: ArrayList<RpkGeometry>
  ): void {
    const areaFrac = Mcrad.monteCarloRadiosityDetermineAreaFraction(scenePatches, sceneGeometries);
    StochasticRelaxation.activeState().initialNumberOfRays =
      globalThis.Math.trunc(StochasticRelaxation.activeState().rayUnitsPerIt * areaFrac);
  }

  /**
Really initialises: before the first iteration step
*/
  public static monteCarloRadiosityReInit(scene: Scene, backfaceCulling: boolean, epsilon: number): void {
    StochasticRelaxation.activeState().setSceneRadiometry(scene.getRadiometry());
    if (StochasticRelaxation.activeState().inited !== 0) {
      return;
    }

    process.stderr.write("Initialising Monte Carlo radiosity ...\n");

    StochasticRelaxation.activeState().setSampler4D(new Sample4d(
      StochasticRelaxation.activeState().sequence ?? Sampler4DSequence.NIEDERREITER
    ));

    StochasticRelaxation.activeState().inited = 1;
    StochasticRelaxation.activeState().cpuSeconds = 0.0;
    StochasticRelaxation.activeState().lastClock = Number(process.hrtime.bigint());
    StochasticRelaxation.activeState().currentIteration = 0;
    StochasticRelaxation.activeState().tracedRays = 0;
    StochasticRelaxation.activeState().prevTracedRays = 0;
    StochasticRelaxation.activeState().numberOfMisses = 0;
    StochasticRelaxation.activeState().importanceTracedRays = 0;
    StochasticRelaxation.activeState().prevImportanceTracedRays = 0;
    StochasticRelaxation.activeState().setSource = StochasticRelaxation.activeState().indirectOnly;
    StochasticRelaxation.activeState().tracedPaths = 0;
    StochasticRelaxation.activeState().controlRadiance.clear();

    StochasticRelaxation.activeState().unShotFlux.clear();
    StochasticRelaxation.activeState().unShotYmp = 0.0;
    StochasticRelaxation.activeState().totalFlux.clear();
    StochasticRelaxation.activeState().totalYmp = 0.0;
    StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux.clear();

    const scenePatches = new ArrayList<Patch>();
    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      scenePatches.add(scene.patchList[i]!);
    }

    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      const patch = scene.patchList[i]!;
      Mcrad.monteCarloRadiosityInitPatch(patch);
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
        globalThis.Math.PI * patch.getArea() *
        (McradP.topLevelStochasticRadiosityElement(patch).importance - McradP.topLevelStochasticRadiosityElement(patch).sourceImportance),
        McradP.getTopLevelPatchUnShotRad(patch)![0]!
      );
      StochasticRelaxation.activeState().unShotYmp += patch.getArea() * globalThis.Math.abs(McradP.topLevelStochasticRadiosityElement(patch).unShotImportance);
      StochasticRelaxation.activeState().totalYmp += patch.getArea() * McradP.topLevelStochasticRadiosityElement(patch).importance;
      StochasticRelaxation.activeState().sourceYmp += patch.getArea() * McradP.topLevelStochasticRadiosityElement(patch).sourceImportance;
      Mcrad.monteCarloRadiosityPatchComputeNewColor(patch, scene.getFaceColors()!);
    }

    const sceneGeometries = new ArrayList<RpkGeometry>();
    for (let i = 0; scene.geometryList !== null && i < scene.geometryList.length; i++) {
      sceneGeometries.add(scene.geometryList[i]!);
    }

    Mcrad.monteCarloRadiosityDetermineInitialNrRays(scenePatches, sceneGeometries);

    Hierarchy.elementHierarchyInit(scene.clusteredRootGeometry as RpkGeometry);

    if (StochasticRelaxation.activeState().importanceDriven !== 0) {
      Mcrad.monteCarloRadiosityUpdateViewImportance(scene, backfaceCulling, epsilon);
      StochasticRelaxation.activeState().importanceUpdatedFromScratch = 1;
    }
  }

  public static monteCarloRadiosityPreStep(scene: Scene, backfaceCulling: boolean, epsilon: number): void {
    if (StochasticRelaxation.activeState().inited === 0) {
      Mcrad.monteCarloRadiosityReInit(scene, backfaceCulling, epsilon);
    }
    if (StochasticRelaxation.activeState().importanceDriven !== 0 && scene.isCameraChanged()) {
      Mcrad.monteCarloRadiosityUpdateViewImportance(scene, backfaceCulling, epsilon);
    }

    StochasticRelaxation.activeState().lastClock = Number(process.hrtime.bigint());
    StochasticRelaxation.activeState().currentIteration++;
  }

  /**
Undoes the effect of mainInitApplication() and all side-effects of Step()
*/
  public static monteCarloRadiosityTerminate(scenePatches: ArrayList<Patch>): void {
    Hierarchy.elementHierarchyTerminate(scenePatches);
    StochasticRelaxation.activeState().inited = 0;
  }

  private static monteCarloRadiosityDiffuseReflectanceAtPoint(patch: Patch, u: number, v: number, epsilon: number): ColorRgbMutable {
    const hit = new RpkRayHit();
    const point = patch.uniformPoint(u, v) ?? new Vector3Dd();
    hit.init(patch, point, patch.getNormal(), patch.material);
    hit.setUv(u, v);
    let result = new ColorRgbMutable();
    result.clear();
    if (hit.getMaterial() !== null) {
      const shadingPointOk = [false];
      hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
      if (shadingPointOk[0]) {
        result = new ColorRgbMutable(hit.getMaterial()!.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null));
      }
    }
    return result;
  }

  private static vertexReflectance(v: RpkVertex): ColorRgbMutable {
    let count = 0;
    const rd = new ColorRgbMutable();

    rd.clear();
    for (let i = 0; v.radianceData !== null && i < v.radianceData.length; i++) {
      const genericElement = v.radianceData[i]!;
      if (genericElement.getClassName() !== ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY) {
        continue;
      }
      const element = genericElement as StochasticRadiosityElement;
      if (element.getRegularSubElements() === null) {
        rd.add(rd, element.getRd());
        count++;
      }
    }

    if (count > 0) {
      rd.scaleInverse(count, rd);
    }

    return rd;
  }

  private static cachedLeaf: StochasticRadiosityElement | null = null;
  private static vrd: ColorRgbMutable[] = [new ColorRgbMutable(), new ColorRgbMutable(), new ColorRgbMutable(), new ColorRgbMutable()];
  private static cachedRd = new ColorRgbMutable();

  private static monteCarloRadiosityInterpolatedReflectanceAtPoint(
    leaf: StochasticRadiosityElement,
    u: number,
    v: number
  ): ColorRgbMutable {
    if (leaf !== null) {
      if (leaf !== Mcrad.cachedLeaf) {
        for (let i = 0; i < leaf.numberOfVertices; i++) {
          Mcrad.vrd[i] = Mcrad.vertexReflectance(leaf.vertices[i] as RpkVertex);
        }
      }
      Mcrad.cachedLeaf = leaf;

      Mcrad.cachedRd.clear();
      switch (leaf.numberOfVertices) {
        case 3:
          Mcrad.cachedRd.interpolateBarycentric(Mcrad.vrd[0]!, Mcrad.vrd[1]!, Mcrad.vrd[2]!, u, v);
          break;
        case 4:
          Mcrad.cachedRd.interpolateBiLinear(Mcrad.vrd[0]!, Mcrad.vrd[1]!, Mcrad.vrd[2]!, Mcrad.vrd[3]!, u, v);
          break;
        default:
          VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "monteCarloRadiosityInterpolatedReflectanceAtPoint", JavaString.format("Invalid nr of vertices %d", leaf.numberOfVertices).toString());
          break;
      }
    }
    return Mcrad.cachedRd;
  }

  /**
Returns the radiance emitted from the patch at the point with parameters
(u,v) into the direction 'dir'
*/
  public static monteCarloRadiosityGetRadiance(
    patch: Patch,
    u: number,
    v: number,
    dir: Vector3Dd,
    smoothShading: boolean,
    epsilon: number
  ): ColorRgbMutable {
    void dir;

    const trueRdAtPoint = Mcrad.monteCarloRadiosityDiffuseReflectanceAtPoint(patch, u, v, epsilon);
    const uu = [u];
    const vv = [v];
    const leaf = StochasticRadiosityElement.stochasticRadiosityElementRegularLeafElementAtPoint(
      McradP.topLevelStochasticRadiosityElement(patch), uu, vv
    );
    const usedRdAtPoint = smoothShading
      ? Mcrad.monteCarloRadiosityInterpolatedReflectanceAtPoint(leaf, uu[0]!, vv[0]!)
      : leaf.getRd();
    const radianceAtPoint = StochasticRadiosityElement.stochasticRadiosityElementDisplayRadianceAtPoint(leaf, uu[0]!, vv[0]!, smoothShading);
    let sourceRad = new ColorRgbMutable();
    sourceRad.clear();

    if (StochasticRelaxation.activeState().show !== WhatToShow.SHOW_INDIRECT_RADIANCE) {
      if (StochasticRelaxation.activeState().doNonDiffuseFirstShot === 0) {
        sourceRad = leaf.sourceRad;
      }
      if (StochasticRelaxation.activeState().indirectOnly !== 0 || StochasticRelaxation.activeState().doNonDiffuseFirstShot !== 0) {
        sourceRad.add(sourceRad, leaf.getEd());
      }
    }
    radianceAtPoint.subtract(radianceAtPoint, sourceRad);

    radianceAtPoint.scalarProduct(radianceAtPoint, trueRdAtPoint);
    radianceAtPoint.divide(radianceAtPoint, usedRdAtPoint);

    radianceAtPoint.add(radianceAtPoint, sourceRad);

    return radianceAtPoint;
  }

  /**
Returns scalar reflectance, for importance propagation
*/
  public static monteCarloRadiosityScalarReflectance(P: Patch, epsilon: number): number {
    return StochasticRadiosityElement.stochasticRadiosityElementScalarReflectance(McradP.topLevelStochasticRadiosityElement(P), epsilon);
  }
}
