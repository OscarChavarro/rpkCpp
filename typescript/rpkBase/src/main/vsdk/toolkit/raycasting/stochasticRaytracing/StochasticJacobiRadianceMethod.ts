import { Random48 } from "../../common/Random48";
import { OutputStream } from "vitral/dist/java/io/OutputStream";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { StringBuilder } from "vitral/dist/java/lang/StringBuilder";
import { System } from "../../../../java/lang/System";
import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { RendererConfiguration } from "../../render/RendererConfiguration";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Camera } from "../../scene/Camera";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { RadianceMethodAlgorithm } from "../../scene/RadianceMethodAlgorithm";
import { Scene } from "../../scene/Scene";
import type { FaceColorTable } from "../../environment/geometry/elements/FaceColorTable";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Element } from "../../environment/geometry/elements/Element";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { Coefficientsmcrad } from "./Coefficientsmcrad";
import { ElementHierarchyState } from "./ElementHierarchyState";
import { HierarchyClusteringMode } from "./HierarchyClusteringMode";
import { Mcrad } from "./Mcrad";
import { Nondiff } from "./Nondiff";
import { StochasticJacobi } from "./StochasticJacobi";
import { StochasticRadiosityBasisState } from "./StochasticRadiosityBasisState";
import { StochasticRadiosityElement } from "./StochasticRadiosityElement";
import { StochasticRaytracingApproximation } from "./StochasticRaytracingApproximation";
import { StochasticRaytracingMethod } from "./StochasticRaytracingMethod";
import { StochasticRelaxation } from "./StochasticRelaxation";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import { Numeric } from "../../environment/geometry/elements/Numeric";

/**
Stochastic Relaxation Radiosity (currently only stochastic Jacobi)
*/
export class StochasticJacobiRadianceMethod extends RadianceMethod {
  private static readonly STRING_LENGTH = 2000;
  private readonly stochasticRelaxationState: StochasticRelaxation;
  private readonly elementHierarchyState: ElementHierarchyState;
  private readonly stochasticRadiosityBasisState: StochasticRadiosityBasisState;

  private static appendStochasticStatsText(
    buffer: StringBuilder,
    offset: number[],
    format: string,
    ...args: unknown[]
  ): void {
    if (offset[0]! >= StochasticJacobiRadianceMethod.STRING_LENGTH - 1) {
      return;
    }

    let text: string;
    try {
      text = JavaString.format(format, ...args).toString();
    }
    catch (_e) {
      text = format;
    }

    const available = StochasticJacobiRadianceMethod.STRING_LENGTH - offset[0]!;
    if (available <= 0) {
      return;
    }
    if (text.length >= available) {
      buffer.append(text, 0, available - 1);
      offset[0] = StochasticJacobiRadianceMethod.STRING_LENGTH - 1;
    }
    else {
      buffer.append(text);
      offset[0]! += text.length;
    }
  }

  public constructor(
    inStochasticRelaxationState: StochasticRelaxation,
    inElementHierarchyState: ElementHierarchyState,
    inStochasticRadiosityBasisState: StochasticRadiosityBasisState
  ) {
    super();
    this.stochasticRelaxationState = inStochasticRelaxationState;
    this.elementHierarchyState = inElementHierarchyState;
    this.stochasticRadiosityBasisState = inStochasticRadiosityBasisState;

    StochasticRelaxation.setActiveState(this.stochasticRelaxationState);
    ElementHierarchyState.setActiveState(this.elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(this.stochasticRadiosityBasisState);
    Mcrad.monteCarloRadiosityDefaults();
    this.className = RadianceMethodAlgorithm.STOCHASTIC_JACOBI;
  }

  public override getRadianceMethodName(): string {
    return "Stochastic Jacobi";
  }

  public override parseOptions(argc: number[], argv: string[]): void {
    void argc;
    void argv;
  }

  private static toArrayList(scenePatches: Patch[] | null): ArrayList<Patch> {
    const out = new ArrayList<Patch>();
    for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
      out.add(scenePatches[i]!);
    }
    return out;
  }

  public override terminate(scenePatches: Patch[]): void {
    StochasticRelaxation.setActiveState(this.stochasticRelaxationState);
    ElementHierarchyState.setActiveState(this.elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(this.stochasticRadiosityBasisState);
    Mcrad.monteCarloRadiosityTerminate(StochasticJacobiRadianceMethod.toArrayList(scenePatches));
  }

  public override getRadiance(
    camera: Camera,
    patch: Patch,
    u: number,
    v: number,
    dir: Vector3Dd,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): ColorRgbMutable {
    StochasticRelaxation.setActiveState(this.stochasticRelaxationState);
    ElementHierarchyState.setActiveState(this.elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(this.stochasticRadiosityBasisState);
    if (camera === null) {
      // camera is intentionally unused in C++ implementation.
    }
    return Mcrad.monteCarloRadiosityGetRadiance(patch, u, v, dir, renderOptions, epsilon);
  }

  public override createPatchData(patch: Patch): Element {
    return Mcrad.monteCarloRadiosityCreatePatchData(patch);
  }

  public override destroyPatchData(patch: Patch): void {
    Mcrad.monteCarloRadiosityDestroyPatchData(patch);
  }

  public override initialize(scene: Scene, toneMapOptions: ToneMappingContext): void {
    StochasticRelaxation.setActiveState(this.stochasticRelaxationState);
    this.stochasticRelaxationState.setSceneRadiometry(scene.getRadiometry());
    ElementHierarchyState.setActiveState(this.elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(this.stochasticRadiosityBasisState);
    ElementHierarchyState.activeState().setRadianceElements(scene.getRadianceElements());
    StochasticRelaxation.activeState().toneMapOptions = toneMapOptions;
    if (StochasticRelaxation.activeState().toneMapOptions === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "StochasticJacobiRadianceMethod::initialize", "Tone mapping context not provided");
    }
    StochasticRelaxation.activeState().method = StochasticRaytracingMethod.STOCHASTIC_RELAXATION_RADIOSITY_METHOD;
    Mcrad.monteCarloRadiosityInit();
  }

  public override getStats(): string {
    StochasticRelaxation.setActiveState(this.stochasticRelaxationState);
    ElementHierarchyState.setActiveState(this.elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(this.stochasticRadiosityBasisState);

    const stats = new StringBuilder();
    const statsOffset = [0];

    StochasticJacobiRadianceMethod.appendStochasticStatsText(stats, statsOffset, "Stochastic Relaxation Radiosity\nStatistics\n\n");
    StochasticJacobiRadianceMethod.appendStochasticStatsText(stats, statsOffset, "Iteration nr: %d\n", StochasticRelaxation.activeState().currentIteration);
    StochasticJacobiRadianceMethod.appendStochasticStatsText(stats, statsOffset, "CPU time: %g secs\n", StochasticRelaxation.activeState().cpuSeconds);
    StochasticJacobiRadianceMethod.appendStochasticStatsText(
      stats,
      statsOffset,
      "%d elements (%d clusters, %d surfaces)\n",
      ElementHierarchyState.activeState().nr_elements,
      ElementHierarchyState.activeState().nr_clusters,
      ElementHierarchyState.activeState().nr_elements - ElementHierarchyState.activeState().nr_clusters
    );
    StochasticJacobiRadianceMethod.appendStochasticStatsText(stats, statsOffset, "Radiance rays: %d\n", StochasticRelaxation.activeState().tracedRays);
    StochasticJacobiRadianceMethod.appendStochasticStatsText(stats, statsOffset, "Importance rays: %d\n", StochasticRelaxation.activeState().importanceTracedRays);

    return stats.toString();
  }

  /**
Randomly returns floor(x) or ceil(x) so that the expected value is equal to x
*/
  private static stochasticRelaxationRadiosityRandomRound(x: number): number {
    let l = globalThis.Math.floor(x);
    if (Random48.drand48() < (x - l)) {
      l++;
    }
    return l;
  }

  private static stochasticRelaxationRadiosityRecomputeDisplayColors(scenePatches: ArrayList<Patch>, faceColors: FaceColorTable): void {
    const topElement = ElementHierarchyState.activeState().topCluster as StochasticRadiosityElement;
    if (topElement !== null) {
      topElement.traverseClusterLeafElements(StochasticRadiosityElement.stochasticRadiosityElementComputeNewVertexColors);
      topElement.traverseClusterLeafElements(StochasticRadiosityElement.stochasticRadiosityElementAdjustTVertexColors);
    }
    else {
      for (let i = 0; scenePatches !== null && i < scenePatches.size(); i++) {
        Mcrad.monteCarloRadiosityPatchComputeNewColor(scenePatches.get(i)!, faceColors);
      }
    }
  }

  /**
Computes quality factor on given leaf element.
*/
  private static stochasticRelaxationRadiosityQualityFactor(elem: StochasticRadiosityElement, w: number, epsilon: number): number {
    if (StochasticRelaxation.activeState().importanceDriven !== 0) {
      return w * elem.importance;
    }
    return w / StochasticRadiosityElement.stochasticRadiosityElementScalarReflectance(elem, epsilon);
  }

  private static stochasticRelaxationRadiosityElementUnShotRadiance(elem: StochasticRadiosityElement): ColorRgbMutable[] {
    return elem.getUnShotRadiance()!;
  }

  private static stochasticRelaxationRadiosityElementIncrementRadiance(elem: StochasticRadiosityElement, w: number): void {
    if (StochasticRelaxation.activeState().discardIncremental !== 0) {
      elem.quality = 0.0;
      if (!StochasticJacobiRadianceMethod.repeatedDiscardIncrementalWarning) {
        VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "stochasticRelaxationRadiosityElementIncrementRadiance", "Solution of incremental Jacobi steps receives zero quality");
      }
      StochasticJacobiRadianceMethod.repeatedDiscardIncrementalWarning = true;
    }
    else {
      elem.quality = StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityQualityFactor(elem, w, Numeric.EPSILON);
    }

    Coefficientsmcrad.stochasticRadiosityAddCoefficients(elem.getRadiance(), elem.getReceivedRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityCopyCoefficients(elem.getUnShotRadiance(), elem.getReceivedRadiance(), elem.basis);
    if (StochasticRelaxation.activeState().setSource !== 0) {
      elem.getRadiance()![0]!.set(elem.getReceivedRadiance()![0]!.r, elem.getReceivedRadiance()![0]!.g, elem.getReceivedRadiance()![0]!.b);
      elem.sourceRad.set(elem.getReceivedRadiance()![0]!.r, elem.getReceivedRadiance()![0]!.g, elem.getReceivedRadiance()![0]!.b);
    }
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getReceivedRadiance(), elem.basis);
  }

  private static stochasticRelaxationRadiosityPrintIncrementalRadianceStats(): void {
    System.err.printf(
      "%g secs., radiance rays = %d (%d not to background), un-shot flux = ",
      StochasticRelaxation.activeState().cpuSeconds,
      StochasticRelaxation.activeState().tracedRays,
      StochasticRelaxation.activeState().tracedRays - StochasticRelaxation.activeState().numberOfMisses
    );
    StochasticRelaxation.activeState().unShotFlux.print(System.err);
    System.err.printf(", total flux = ");
    StochasticRelaxation.activeState().totalFlux.print(System.err);
    System.err.printf(", indirect importance weighted un-shot flux = ");
    StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux.print(System.err);
    System.err.printf("\n");
  }

  private static stochasticRelaxationRadiosityDoIncrementalRadianceIterations(
    scene: Scene,
    radianceMethod: RadianceMethod,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): void {
    let refUnShot: number;
    let stepNumber = 0;

    const weightedSampling = StochasticRelaxation.activeState().weightedSampling;
    const importanceDriven = StochasticRelaxation.activeState().importanceDriven;
    if (StochasticRelaxation.activeState().incrementalUsesImportance === 0) {
      StochasticRelaxation.activeState().importanceDriven = 0;
    }
    StochasticRelaxation.activeState().weightedSampling = 0;

    StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityPrintIncrementalRadianceStats();
    refUnShot = StochasticRelaxation.activeState().unShotFlux.sumAbsComponents();
    if (StochasticRelaxation.activeState().incrementalUsesImportance !== 0) {
      refUnShot = StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux.sumAbsComponents();
    }
    while (true) {
      let unShotFraction: number;
      let numberOfRays: number;
      unShotFraction = StochasticRelaxation.activeState().unShotFlux.sumAbsComponents() / refUnShot;
      if (StochasticRelaxation.activeState().incrementalUsesImportance !== 0) {
        unShotFraction = StochasticRelaxation.activeState().indirectImportanceWeightedUnShotFlux.sumAbsComponents() / refUnShot;
      }
      if (unShotFraction < 0.01) {
        break;
      }
      const approx = (StochasticRelaxation.activeState().approximationOrderType
        ?? StochasticRaytracingApproximation.CONSTANT) as number;
      numberOfRays = StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityRandomRound(
        unShotFraction * StochasticRelaxation.activeState().initialNumberOfRays
        * StochasticRadiosityBasisState.activeState().approxDesc[approx]!.basis_size
      );

      stepNumber++;
      System.err.printf(
        "Incremental radiance propagation step %d: %.3f%% un-shot power left.\n",
        stepNumber,
        100.0 * unShotFraction
      );

      StochasticJacobi.doStochasticJacobiIteration(
        scene.getSceneQuery() as SceneQuery,
        scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
        numberOfRays,
        StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementUnShotRadiance,
        null,
        StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementIncrementRadiance,
        StochasticJacobiRadianceMethod.toArrayList(scene.patchList),
        renderOptions, epsilon
      );

      StochasticRelaxation.activeState().setSource = 0;

      Mcrad.monteCarloRadiosityUpdateCpuSecs();
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityPrintIncrementalRadianceStats();
      if (unShotFraction > 0.3) {
        StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityRecomputeDisplayColors(
          StochasticJacobiRadianceMethod.toArrayList(scene.patchList),
          scene.getFaceColors()!
        );
      }
    }

    StochasticRelaxation.activeState().importanceDriven = importanceDriven;
    StochasticRelaxation.activeState().weightedSampling = weightedSampling;

    if (radianceMethod === null) {
      // radianceMethod is intentionally unused in C++ implementation.
    }
  }

  private static stochasticRelaxationRadiosityElementUnShotImportance(elem: StochasticRadiosityElement): number {
    return elem.unShotImportance;
  }

  private static stochasticRelaxationRadiosityElementIncrementImportance(elem: StochasticRadiosityElement, w: number): void {
    if (w < -1) {
      // Keep C++ signature.
    }
    elem.importance += elem.receivedImportance;
    elem.unShotImportance = elem.receivedImportance;
    elem.receivedImportance = 0.0;
  }

  private static stochasticRelaxationRadiosityPrintIncrementalImportanceStats(): void {
    System.err.printf(
      "%g secs., importance rays = %d, un-shot importance = %g, total importance = %g, total area = %g\n",
      StochasticRelaxation.activeState().cpuSeconds,
      StochasticRelaxation.activeState().importanceTracedRays,
      StochasticRelaxation.activeState().unShotYmp,
      StochasticRelaxation.activeState().totalYmp,
      StochasticRelaxation.activeState().getSceneRadiometry().getTotalArea()
    );
  }

  private static stochasticRelaxationRadiosityDoIncrementalImportanceIterations(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    scenePatches: ArrayList<Patch>,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): void {
    let stepNumber = 0;
    const radianceDriven = StochasticRelaxation.activeState().radianceDriven;
    const doHMeshing = ElementHierarchyState.activeState().do_h_meshing;
    const clustering = ElementHierarchyState.activeState().clustering;
    const weightedSampling = StochasticRelaxation.activeState().weightedSampling;

    if (StochasticRelaxation.activeState().sourceYmp < epsilon) {
      process.stderr.write("No source importance!!\n");
      return;
    }

    StochasticRelaxation.activeState().radianceDriven = 0;
    ElementHierarchyState.activeState().do_h_meshing = 0;
    ElementHierarchyState.activeState().clustering = HierarchyClusteringMode.NO_CLUSTERING;
    StochasticRelaxation.activeState().weightedSampling = 0;

    StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityPrintIncrementalRadianceStats();
    while (true) {
      const unShotFraction = StochasticRelaxation.activeState().unShotYmp / StochasticRelaxation.activeState().sourceYmp;
      const numberOfRays = StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityRandomRound(
        unShotFraction * StochasticRelaxation.activeState().initialNumberOfRays
      );
      if (unShotFraction < 0.01) {
        break;
      }

      stepNumber++;
      System.err.printf(
        "Incremental importance propagation step %d: %.3f%% un-shot importance left.\n",
        stepNumber,
        100.0 * unShotFraction
      );

      StochasticJacobi.doStochasticJacobiIteration(
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        numberOfRays,
        null,
        StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementUnShotImportance,
        StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementIncrementImportance,
        scenePatches,
        renderOptions, epsilon
      );

      Mcrad.monteCarloRadiosityUpdateCpuSecs();
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityPrintIncrementalImportanceStats();
    }

    StochasticRelaxation.activeState().radianceDriven = radianceDriven;
    ElementHierarchyState.activeState().do_h_meshing = doHMeshing;
    ElementHierarchyState.activeState().clustering = clustering;
    StochasticRelaxation.activeState().weightedSampling = weightedSampling;
  }

  private static stochasticRelaxationRadiosityElementRadiance(elem: StochasticRadiosityElement): ColorRgbMutable[] {
    return elem.getRadiance()!;
  }

  private static stochasticRelaxationRadiosityElementUpdateRadiance(elem: StochasticRadiosityElement, w: number): void {
    let k = StochasticRelaxation.activeState().prevTracedRays /
      (StochasticRelaxation.activeState().tracedRays > 0 ? StochasticRelaxation.activeState().tracedRays : 1);

    if (StochasticRelaxation.activeState().naiveMerging === 0) {
      const quality = StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityQualityFactor(elem, w, Numeric.EPSILON);
      if (elem.quality < VSDK.EPSILON) {
        k = 0.0;
      }
      else if (quality < VSDK.EPSILON) {
        k = 1.0;
      }
      else if (elem.quality + quality > VSDK.EPSILON) {
        k = elem.quality / (elem.quality + quality);
      }
      else {
        k = 0.0;
      }
      elem.quality += quality;
    }

    elem.getRadiance()![0]!.subtract(elem.getRadiance()![0]!, elem.sourceRad);

    Coefficientsmcrad.stochasticRadiosityScaleCoefficients(k, elem.getRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityScaleCoefficients((1.0 - k), elem.getReceivedRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityAddCoefficients(elem.getRadiance(), elem.getReceivedRadiance(), elem.basis);

    elem.getRadiance()![0]!.add(elem.getRadiance()![0]!, elem.sourceRad);

    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getUnShotRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getReceivedRadiance(), elem.basis);
  }

  private static stochasticRelaxationRadiosityPrintRegularStats(): void {
    System.err.printf(
      "%g secs., radiance rays = %d (%d not to background), un-shot flux = ",
      StochasticRelaxation.activeState().cpuSeconds,
      StochasticRelaxation.activeState().tracedRays,
      StochasticRelaxation.activeState().tracedRays - StochasticRelaxation.activeState().numberOfMisses
    );
    System.err.printf(", total flux = ");
    StochasticRelaxation.activeState().totalFlux.print(System.err);
    if (StochasticRelaxation.activeState().importanceDriven !== 0) {
      System.err.printf(
        "\ntotal importance rays = %d, total importance = %g, total area = %g",
        StochasticRelaxation.activeState().importanceTracedRays,
        StochasticRelaxation.activeState().totalYmp,
        StochasticRelaxation.activeState().getSceneRadiometry().getTotalArea()
      );
    }
    System.err.printf("\n");
  }

  private static stochasticRelaxationRadiosityDoRegularRadianceIteration(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    scenePatches: ArrayList<Patch>,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): void {
    System.err.printf("Regular radiance iteration %d:\n", StochasticRelaxation.activeState().currentIteration);
    StochasticJacobi.doStochasticJacobiIteration(
      sceneQuery,
      sceneWorldSceneQueryWorkspace,
      StochasticRelaxation.activeState().raysPerIteration,
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementRadiance,
      null,
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementUpdateRadiance,
      scenePatches,
      renderOptions, epsilon
    );

    Mcrad.monteCarloRadiosityUpdateCpuSecs();
    StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityPrintRegularStats();
  }

  private static stochasticRelaxationRadiosityElementImportance(elem: StochasticRadiosityElement): number {
    return elem.importance;
  }

  private static stochasticRelaxationRadiosityElementUpdateImportance(elem: StochasticRadiosityElement, w: number): void {
    if (w < -1) {
      // Keep C++ signature.
    }
    const k = StochasticRelaxation.activeState().prevImportanceTracedRays /
      StochasticRelaxation.activeState().importanceTracedRays;

    elem.importance =
      k * (elem.importance - elem.sourceImportance) + (1.0 - k) * elem.receivedImportance + elem.sourceImportance;
    elem.unShotImportance = 0.0;
    elem.receivedImportance = 0.0;
  }

  private static stochasticRelaxationRadiosityDoRegularImportanceIteration(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    scenePatches: ArrayList<Patch>,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): void {
    let numberOfRays: number;
    const doHierarchicMeshing = ElementHierarchyState.activeState().do_h_meshing;
    const clustering = ElementHierarchyState.activeState().clustering;
    const weightedSampling = StochasticRelaxation.activeState().weightedSampling;
    ElementHierarchyState.activeState().do_h_meshing = 0;
    ElementHierarchyState.activeState().clustering = HierarchyClusteringMode.NO_CLUSTERING;
    StochasticRelaxation.activeState().weightedSampling = 0;

    numberOfRays = StochasticRelaxation.activeState().importanceRaysPerIteration;
    System.err.printf("Regular importance iteration %d:\n", StochasticRelaxation.activeState().currentIteration);

    StochasticJacobi.doStochasticJacobiIteration(
      sceneQuery,
      sceneWorldSceneQueryWorkspace,
      numberOfRays,
      null,
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementImportance,
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementUpdateImportance,
      scenePatches,
      renderOptions, epsilon
    );

    Mcrad.monteCarloRadiosityUpdateCpuSecs();
    StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityPrintRegularStats();

    ElementHierarchyState.activeState().do_h_meshing = doHierarchicMeshing;
    ElementHierarchyState.activeState().clustering = clustering;
    StochasticRelaxation.activeState().weightedSampling = weightedSampling;
  }

  /**
Resets to zero all kind of things that should be reset to zero after a first
iteration.
*/
  private static stochasticRelaxationRadiosityElementDiscardIncremental(element: Element): void {
    const stochasticRadiosityElement = element as StochasticRadiosityElement;

    if (stochasticRadiosityElement === null) {
      return;
    }

    stochasticRadiosityElement.quality = 0.0;
    stochasticRadiosityElement.traverseAllChildren(StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementDiscardIncremental);
  }

  private static stochasticRelaxationRadiosityDiscardIncremental(): void {
    StochasticRelaxation.activeState().tracedRays = 0;
    StochasticRelaxation.activeState().prevTracedRays = 0;

    StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityElementDiscardIncremental(
      ElementHierarchyState.activeState().topCluster as Element
    );
  }

  public override doStep(scene: Scene, renderOptions: RendererConfiguration, epsilon: number): boolean {
    StochasticRelaxation.setActiveState(this.stochasticRelaxationState);
    ElementHierarchyState.setActiveState(this.elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(this.stochasticRadiosityBasisState);
    Mcrad.monteCarloRadiosityPreStep(scene, renderOptions, epsilon);

    const scenePatches = StochasticJacobiRadianceMethod.toArrayList(scene.patchList);

    if (StochasticRelaxation.activeState().currentIteration === 1) {
      if (StochasticRelaxation.activeState().doNonDiffuseFirstShot !== 0) {
        Nondiff.doNonDiffuseFirstShot(scene, this, renderOptions, epsilon);
      }
      const initialNrOfRays = StochasticRelaxation.activeState().tracedRays;

      if (StochasticRelaxation.activeState().importanceDriven !== 0) {
        if (StochasticRelaxation.activeState().incrementalUsesImportance === 0) {
          VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "", "Importance is only used from the second iteration on ...");
        }
        else if (StochasticRelaxation.activeState().importanceUpdated !== 0) {
          StochasticRelaxation.activeState().importanceUpdated = 0;

          StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityDoIncrementalImportanceIterations(
            scene.getSceneQuery() as SceneQuery,
            scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
            scenePatches,
            renderOptions, epsilon
          );
          if (StochasticRelaxation.activeState().importanceUpdatedFromScratch !== 0) {
            StochasticRelaxation.activeState().importanceRaysPerIteration =
              StochasticRelaxation.activeState().importanceTracedRays;
          }
        }
      }
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityDoIncrementalRadianceIterations(
        scene,
        this,
        renderOptions, epsilon
      );

      StochasticRelaxation.activeState().raysPerIteration =
        StochasticRelaxation.activeState().tracedRays - initialNrOfRays;

      if (StochasticRelaxation.activeState().discardIncremental !== 0) {
        StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityDiscardIncremental();
      }
    }
    else {
      if (StochasticRelaxation.activeState().importanceDriven !== 0) {
        if (StochasticRelaxation.activeState().importanceUpdated !== 0) {
          StochasticRelaxation.activeState().importanceUpdated = 0;

          StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityDoIncrementalImportanceIterations(
            scene.getSceneQuery() as SceneQuery,
            scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
            scenePatches,
            renderOptions, epsilon
          );
          if (StochasticRelaxation.activeState().importanceUpdatedFromScratch !== 0) {
            StochasticRelaxation.activeState().importanceRaysPerIteration =
              StochasticRelaxation.activeState().importanceTracedRays;
          }
        }
        else {
          StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityDoRegularImportanceIteration(
            scene.getSceneQuery() as SceneQuery,
            scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
            scenePatches,
            renderOptions, epsilon
          );
        }
      }
      StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityDoRegularRadianceIteration(
        scene.getSceneQuery() as SceneQuery,
        scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
        scenePatches,
        renderOptions, epsilon
      );
    }

    StochasticJacobiRadianceMethod.stochasticRelaxationRadiosityRecomputeDisplayColors(scenePatches, scene.getFaceColors()!);

    process.stderr.write(`${this.getStats()}\n`);

    return false;
  }

  private static repeatedDiscardIncrementalWarning = false;
}
