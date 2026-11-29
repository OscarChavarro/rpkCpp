import { OutputStream } from "vitral/dist/java/io/OutputStream";
import type { DirectPotentialTable } from "../scene/DirectPotentialTable";
import type { FaceColorTable } from "../environment/geometry/elements/FaceColorTable";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { ColorRgbMutable } from "../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { RendererConfiguration } from "../material/RendererConfiguration";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Statistics } from "../common/statistics/Statistics";
import { VrmlWriter } from "../io/wrl/VrmlWriter";
import { BsdfComponent } from "../material/BsdfComponent";
import { XxdfComponentFlag } from "../material/XxdfComponentFlag";
import { PatchVisitor } from "../numericalAnalysis/PatchVisitor";
import { ClusterCreationStrategy } from "./processing/ClusterCreationStrategy";
import { GatheringClusteredStrategy } from "./processing/GatheringClusteredStrategy";
import { GatheringSimpleStrategy } from "./processing/GatheringSimpleStrategy";
import { GatheringStrategy } from "./processing/GatheringStrategy";
import { ScratchVisibilityStrategy } from "./processing/ScratchVisibilityStrategy";
import { ShootingStrategy } from "./processing/ShootingStrategy";
import { Camera } from "../scene/Camera";
import { RadianceMethod } from "../scene/RadianceMethod";
import { RadianceMethodAlgorithm } from "../scene/RadianceMethodAlgorithm";
import { Scene } from "../scene/Scene";
import { Element } from "../environment/geometry/elements/Element";
import { Patch } from "../environment/geometry/elements/Patch";
import { ToneMap } from "../tonemap/ToneMap";
import { ToneMappingContext } from "../tonemap/ToneMappingContext";
import { GalerkinBasis } from "./GalerkinBasis";
import { GalerkinClusteringStrategy } from "./GalerkinClusteringStrategy";
import { GalerkinElement } from "./GalerkinElement";
import { RefinementWorkers } from "./processing/RefinementWorkers";
import { GalerkinIterationMethod } from "./GalerkinIterationMethod";
import { GalerkinState } from "./GalerkinState";
import { Interaction } from "./Interaction";

export class GalerkinRadianceMethod extends RadianceMethod {
  private static readonly STRING_LENGTH = 2000;
  private static readonly ALL_XXDF_COMPONENTS =
    XxdfComponentFlag.DIFFUSE_COMPONENT
    | XxdfComponentFlag.GLOSSY_COMPONENT
    | XxdfComponentFlag.SPECULAR_COMPONENT;
  private static readonly ALL_BSDF_COMPONENTS =
    BsdfComponent.BRDF_DIFFUSE_COMPONENT
    | BsdfComponent.BRDF_GLOSSY_COMPONENT
    | BsdfComponent.BRDF_SPECULAR_COMPONENT
    | BsdfComponent.BTDF_DIFFUSE_COMPONENT
    | BsdfComponent.BTDF_GLOSSY_COMPONENT
    | BsdfComponent.BTDF_SPECULAR_COMPONENT;

  private gatheringStrategy: GatheringStrategy | null;
  private static vrmlOutputStream: OutputStream | null = null;
  private static numberOfWrites = 0;
  private static vertexId = 0;

  public static galerkinState = new GalerkinState();

  public static freeMemory(): void {
    ScratchVisibilityStrategy.scratchTerminate(GalerkinRadianceMethod.galerkinState);
  }

  // The scene's display colors, bound when the method is initialized; only
  // terminate reads it (see there)
  private static faceColors: FaceColorTable | null = null;

  /**
  Recomputes the color of a patch using ambient radiance term, ... if requested for
  */
  public static recomputePatchColor(patch: Patch, faceColors: FaceColorTable): void {
    if (patch === null || !(GalerkinRadianceMethod.galerkinState.boundElement(patch) instanceof GalerkinElement)) {
      return;
    }

    const element = GalerkinRadianceMethod.galerkinState.topLevelElement(patch);
    const reflectivity = element.getRd();
    const radVis = new ColorRgbMutable(0.0, 0.0, 0.0);

    // Compute the patches color based on its radiance + ambient radiance if desired
    if (GalerkinRadianceMethod.galerkinState.useAmbientRadiance !== 0) {
      radVis.scalarProduct(reflectivity, GalerkinRadianceMethod.galerkinState.ambientRadiance);
      radVis.add(radVis, (element.getRadiance() as ColorRgbMutable[])[0]!);
      const patchColor = new ColorRgbMutable(0.0, 0.0, 0.0);
      ToneMap.radianceToRgb(
        radVis,
        patchColor,
        GalerkinRadianceMethod.galerkinState.toneMapOptions as ToneMappingContext,
      );
      faceColors.set(patch.getFaceIndex(), patchColor);
    }
    else {
      const patchColor = new ColorRgbMutable(0.0, 0.0, 0.0);
      ToneMap.radianceToRgb(
        (element.getRadiance() as ColorRgbMutable[])[0]!,
        patchColor,
        GalerkinRadianceMethod.galerkinState.toneMapOptions as ToneMappingContext,
      );
      faceColors.set(patch.getFaceIndex(), patchColor);
    }
    patch.computeVertexColors(faceColors);
  }

  public constructor() {
    super();
    this.className = RadianceMethodAlgorithm.GALERKIN;
    this.gatheringStrategy = null;
  }

  public override getRadianceMethodName(): string {
    return "Galerkin";
  }

  public setStrategy(): void {
    this.gatheringStrategy = null;
    if (GalerkinRadianceMethod.galerkinState.clustered !== 0) {
      this.gatheringStrategy = new GatheringClusteredStrategy();
    }
    else {
      this.gatheringStrategy = new GatheringSimpleStrategy();
    }
  }

  public override parseOptions(argc: number[], argv: string[]): void {
    if (argc !== null || argv !== null) {
      // Nothing to parse in this migration step.
    }
  }

  private static patchInit(patch: Patch, directPotentials: DirectPotentialTable, faceColors: FaceColorTable): void {
    if (patch === null || !(GalerkinRadianceMethod.galerkinState.boundElement(patch) instanceof GalerkinElement)) {
      return;
    }

    const element = GalerkinRadianceMethod.galerkinState.topLevelElement(patch);
    const selfEmittanceRadiance = element.getEd();

    if (GalerkinRadianceMethod.galerkinState.useConstantRadiance !== 0) {
      // See Neumann et-al, "The Constant Radiosity Step", Euro-graphics Rendering Workshop
      // '95, Dublin, Ireland, June 1995, p 336-344
      if (GalerkinRadianceMethod.galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
        (element.getUnShotRadiance() as ColorRgbMutable[])[0]!.subtract(
          (element.getRadiance() as ColorRgbMutable[])[0]!,
          GalerkinRadianceMethod.galerkinState.constantRadiance,
        );
      }
    }
    else {
      (element.getRadiance() as ColorRgbMutable[])[0]!.set(selfEmittanceRadiance.r, selfEmittanceRadiance.g, selfEmittanceRadiance.b);
      if (GalerkinRadianceMethod.galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
        (element.getUnShotRadiance() as ColorRgbMutable[])[0]!.set(
          (element.getRadiance() as ColorRgbMutable[])[0]!.r,
          (element.getRadiance() as ColorRgbMutable[])[0]!.g,
          (element.getRadiance() as ColorRgbMutable[])[0]!.b,
        );
      }
    }

    if (GalerkinRadianceMethod.galerkinState.importanceDriven !== 0) {
      switch (GalerkinRadianceMethod.galerkinState.galerkinIterationMethod) {
        case GalerkinIterationMethod.GAUSS_SEIDEL:
        case GalerkinIterationMethod.JACOBI:
        case GalerkinIterationMethod.PARALLEL_JACOBI:
          element.setPotential(directPotentials.get(patch.getFaceIndex()));
          break;
        case GalerkinIterationMethod.SOUTH_WELL:
          element.setPotential(directPotentials.get(patch.getFaceIndex()));
          element.setUnShotPotential(directPotentials.get(patch.getFaceIndex()));
          break;
        default:
          VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "patchInit", "Invalid iteration method");
      }
    }

    GalerkinRadianceMethod.recomputePatchColor(patch, faceColors);
  }

  public override initialize(scene: Scene, toneMapOptions: ToneMappingContext): void {
    GalerkinRadianceMethod.galerkinState.setRadianceElements(scene.getRadianceElements());
    GalerkinRadianceMethod.faceColors = scene.getFaceColors();
    GalerkinRadianceMethod.galerkinState.toneMapOptions = toneMapOptions;
    if (GalerkinRadianceMethod.galerkinState.toneMapOptions === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "GalerkinRadianceMethod::initialize", "Tone mapping context not provided");
    }

    GalerkinRadianceMethod.galerkinState.iterationNumber = 0;
    GalerkinRadianceMethod.galerkinState.cpuSeconds = 0.0;

    GalerkinElement.initializeBasis();
    GalerkinRadianceMethod.galerkinState.prepareLinks();

    // C++ copies the values (ColorRgb assignment): the state's colours are its
    // own, the shooting iterations change the ambient radiance in place
    const estimatedAverageRadiance = Statistics.instance().radiance.estimatedAverageRadiance;
    GalerkinRadianceMethod.galerkinState.constantRadiance.set(estimatedAverageRadiance.r, estimatedAverageRadiance.g, estimatedAverageRadiance.b);
    if (GalerkinRadianceMethod.galerkinState.useConstantRadiance !== 0) {
      GalerkinRadianceMethod.galerkinState.ambientRadiance.clear();
    }
    else {
      GalerkinRadianceMethod.galerkinState.ambientRadiance.set(estimatedAverageRadiance.r, estimatedAverageRadiance.g, estimatedAverageRadiance.b);
    }

    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      GalerkinRadianceMethod.patchInit(scene.patchList[i]!, scene.getDirectPotentials()!, scene.getFaceColors()!);
    }

    GalerkinRadianceMethod.galerkinState.topCluster = ClusterCreationStrategy.createClusterHierarchy(
      scene.clusteredRootGeometry,
      GalerkinRadianceMethod.galerkinState,
    );

    if (GalerkinRadianceMethod.galerkinState.clusteringStrategy === GalerkinClusteringStrategy.Z_VISIBILITY) {
      ScratchVisibilityStrategy.scratchInit(GalerkinRadianceMethod.galerkinState);
    }
  }

  public override doStep(scene: Scene, renderOptions: RendererConfiguration): boolean {
    if (GalerkinRadianceMethod.galerkinState.iterationNumber < 0) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "doGalerkinOneStep", "method not initialized");
      return true;
    }

    GalerkinRadianceMethod.galerkinState.iterationNumber++;
    GalerkinRadianceMethod.galerkinState.lastClock = process.hrtime.bigint();

    let done: boolean;
    switch (GalerkinRadianceMethod.galerkinState.galerkinIterationMethod) {
      case GalerkinIterationMethod.JACOBI:
      case GalerkinIterationMethod.PARALLEL_JACOBI:
      case GalerkinIterationMethod.GAUSS_SEIDEL:
        if (this.gatheringStrategy === null) {
          this.setStrategy();
        }
        done = (this.gatheringStrategy as GatheringStrategy).doGatheringIteration(
          scene,
          GalerkinRadianceMethod.galerkinState,
          renderOptions,
        );
        break;
      case GalerkinIterationMethod.SOUTH_WELL:
        done = ShootingStrategy.doShootingStep(scene, GalerkinRadianceMethod.galerkinState, renderOptions);
        break;
      default:
        VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "doGalerkinOneStep", JavaString.vformat("Invalid iteration method %s\n", [GalerkinRadianceMethod.galerkinState.galerkinIterationMethod, ]));
        done = true;
        break;
    }

    GalerkinRadianceMethod.updateCpuSecs();
    return done;
  }

  private static galerkinDestroyClusterHierarchy(clusterElement: GalerkinElement): void {
    if (clusterElement === null || !clusterElement.isCluster()) {
      return;
    }

    for (let i = 0;
      clusterElement.getIrregularSubElements() !== null && i < clusterElement.getIrregularSubElements()!.length;
      i++) {
      const child = clusterElement.getIrregularSubElements()![i];
      if (child instanceof GalerkinElement) {
        GalerkinRadianceMethod.galerkinDestroyClusterHierarchy(child as GalerkinElement);
      }
    }
    // C++ deletes the cluster here (terminate calls this once for the whole
    // hierarchy, the top cluster included: the C++ double delete of the top
    // cluster has no TypeScript counterpart)
    clusterElement.destroy();
  }

  private static regularSubdivisionDepth(element: GalerkinElement): number {
    if (element === null || element.getRegularSubElements() === null) {
      return 0;
    }
    let maxChildDepth = 0;
    for (let i = 0; i < 4; i++) {
      if (element.getRegularSubElements()![i] instanceof GalerkinElement) {
        const childDepth = GalerkinRadianceMethod.regularSubdivisionDepth(
          element.getRegularSubElements()![i] as GalerkinElement,
        );
        if (childDepth > maxChildDepth) {
          maxChildDepth = childDepth;
        }
      }
    }
    return 1 + maxChildDepth;
  }

  public override terminate(scenePatches: Patch[]): void {
    if (GalerkinRadianceMethod.galerkinState.clusteringStrategy === GalerkinClusteringStrategy.Z_VISIBILITY) {
      ScratchVisibilityStrategy.scratchTerminate(GalerkinRadianceMethod.galerkinState);
    }

    if (scenePatches !== null) {
      for (let i = 0; i < scenePatches.length; i++) {
        const patch = scenePatches[i]!;
        if (patch !== null && GalerkinRadianceMethod.faceColors !== null) {
          GalerkinRadianceMethod.recomputePatchColor(patch, GalerkinRadianceMethod.faceColors);
        }
      }
    }

    if (GalerkinRadianceMethod.galerkinState.topCluster !== null) {
      GalerkinRadianceMethod.galerkinDestroyClusterHierarchy(
        GalerkinRadianceMethod.galerkinState.topCluster,
      );
      GalerkinRadianceMethod.galerkinState.topCluster = null;
    }
    GalerkinRadianceMethod.galerkinState.iterationNumber = -1;
  }

  private static updateCpuSecs(): void {
    const t = process.hrtime.bigint();
    GalerkinRadianceMethod.galerkinState.cpuSeconds += Number(t - GalerkinRadianceMethod.galerkinState.lastClock) / 1_000_000_000.0;
    GalerkinRadianceMethod.galerkinState.lastClock = t;
  }

  private computePatchRadiance(patch: Patch, u: number, v: number): ColorRgbMutable {
    if (patch === null) {
      const black = new ColorRgbMutable();
      black.clear();
      return black;
    }

    if (patch.getFace().hasJacobian()) {
      const uu = [u];
      const vv = [v];
      patch.biLinearToUniform(uu, vv);
      u = uu[0]!;
      v = vv[0]!;
    }

    const topLevelElement = GalerkinElement.fromPatch(GalerkinRadianceMethod.galerkinState, patch);
    if (topLevelElement === null) {
      const black = new ColorRgbMutable();
      black.clear();
      return black;
    }
    const uu = [u];
    const vv = [v];
    const leaf = topLevelElement.regularLeafAtPoint(uu, vv);
    const rad = GalerkinBasis.radianceAtPoint(leaf, leaf.getRadiance(), uu[0]!, vv[0]!);

    if (GalerkinRadianceMethod.galerkinState.useAmbientRadiance !== 0) {
      const reflectivity = GalerkinRadianceMethod.galerkinState.topLevelElement(patch).getRd();
      const ambientRadiance = new ColorRgbMutable();
      ambientRadiance.scalarProduct(reflectivity, GalerkinRadianceMethod.galerkinState.ambientRadiance);
      rad.add(rad, ambientRadiance);
    }

    return rad;
  }

  public override getRadiance(
    camera: Camera,
    patch: Patch,
    u: number,
    v: number,
    dir: Vector3Dd,
    renderOptions: RendererConfiguration,
  ): ColorRgbMutable {
    if (camera !== null || dir !== null || renderOptions !== null) {
      // Parameters intentionally unused in this method.
    }
    return this.computePatchRadiance(patch, u, v);
  }

  /**
  Radiance data for a Patch is a surface element
  */
  public override createPatchData(patch: Patch): Element {
    // TypeScript: parallel Jacobi over several threads keeps the tables of
    // the state in shared memory, from the first element on
    RefinementWorkers.prepareAllocator(GalerkinRadianceMethod.galerkinState);
    return new GalerkinElement(patch, GalerkinRadianceMethod.galerkinState);
  }

  public override destroyPatchData(patch: Patch): void {
    if (patch === null) {
      return;
    }
    // Elements are bound once the method has been initialized; the caller
    // clears the binding in the scene's RadianceElementTable. C++ deletes the
    // element: its rows go back to the element and link tables
    const radianceElements = GalerkinRadianceMethod.galerkinState.getRadianceElements();
    if (radianceElements !== null) {
      const element = radianceElements.get(patch.getFaceIndex());
      if (element instanceof GalerkinElement) {
        element.destroy();
      }
    }
  }

  public override getStats(): string {
    let stats = "";
    stats += "Galerkin Radiosity Statistics:\n\n";
    stats += `Iteration nr: ${GalerkinRadianceMethod.galerkinState.iterationNumber}\n`;
    stats += `Nr. elements: ${GalerkinElement.getNumberOfElements()}\n`;
    stats += `clusters: ${GalerkinElement.getNumberOfClusters()}\n`;
    stats += `surface elements: ${GalerkinElement.getNumberOfSurfaceElements()}\n`;
    stats += `Nr. interactions: ${Interaction.getNumberOfInteractions()}\n`;
    stats += `cluster to cluster: ${Interaction.getNumberOfClusterToClusterInteractions()}\n`;
    stats += `cluster to surface: ${Interaction.getNumberOfClusterToSurfaceInteractions()}\n`;
    stats += `surface to cluster: ${Interaction.getNumberOfSurfaceToClusterInteractions()}\n`;
    stats += `surface to surface: ${Interaction.getNumberOfSurfaceToSurfaceInteractions()}\n`;
    stats += `shadow hits: ${Statistics.instance().shadow.numberOfShadowRays}\n`;
    stats += `shadow hits cached: ${Statistics.instance().shadow.numberOfShadowCacheHits}\n`;
    stats += `CPU time: ${GalerkinRadianceMethod.galerkinState.cpuSeconds} secs\n`;
    stats += `Clustered: ${GalerkinRadianceMethod.galerkinState.clustered}\n`;
    stats += `Importance driven: ${GalerkinRadianceMethod.galerkinState.importanceDriven}\n`;
    return stats;
  }

  public override writeVRML(
    camera: Camera,
    outputStream: OutputStream,
    renderOptions: RendererConfiguration,
  ): void {
    if (camera === null || outputStream === null || renderOptions === null) {
      return;
    }

    VrmlWriter.writeHeader(camera, outputStream, renderOptions);
    GalerkinRadianceMethod.vrmlOutputStream = outputStream;
    GalerkinRadianceMethod.writeCoords();
    GalerkinRadianceMethod.writeColors(renderOptions);
    GalerkinRadianceMethod.writeCoordIndicesTopCluster();
    VrmlWriter.writeTrailer(outputStream);
  }

  private static formatToString(format: string | null, ...argumentsList: unknown[]): string {
    if (format === null) {
      return "";
    }
    return JavaString.vformat(format, argumentsList);
  }

  private static writeFormatted(format: string | null, ...argumentsList: unknown[]): void {
    if (GalerkinRadianceMethod.vrmlOutputStream === null || format === null) {
      return;
    }

    let text = "";
    try {
      text = GalerkinRadianceMethod.formatToString(format, ...argumentsList);
    }
    catch (_ignored) {
      text = "";
    }

    if (text.length <= 0) {
      return;
    }

    const bytes = Buffer.from(text, "utf8");
    try {
      GalerkinRadianceMethod.vrmlOutputStream.writeBytes(bytes, 0, bytes.length);
    }
    catch (_ignored) {
    }
  }

  private static writeVertexCoord(p: Vector3Dd): void {
    if (p === null) {
      return;
    }
    if (GalerkinRadianceMethod.numberOfWrites > 0) {
      GalerkinRadianceMethod.writeFormatted("%s", ", ");
    }
    GalerkinRadianceMethod.numberOfWrites++;
    if (GalerkinRadianceMethod.numberOfWrites % 4 === 0) {
      GalerkinRadianceMethod.writeFormatted("%s", "\n\t  ");
    }
    GalerkinRadianceMethod.writeFormatted("%g %g %g", p.x(), p.y(), p.z());
    GalerkinRadianceMethod.vertexId++;
  }

  private static writeVertexCoords(element: Element): void {
    if (!(element instanceof GalerkinElement)) {
      return;
    }
    const galerkinElement = element as GalerkinElement;
    const v: Vector3Dd[] = [
      new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(),
      new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(),
    ];
    const numberOfVertices = galerkinElement.vertices(v);
    for (let i = 0; i < numberOfVertices; i++) {
      GalerkinRadianceMethod.writeVertexCoord(v[i]!);
    }
  }

  private static writeCoords(): void {
    if (GalerkinRadianceMethod.galerkinState.topCluster === null) {
      return;
    }
    GalerkinRadianceMethod.numberOfWrites = 0;
    GalerkinRadianceMethod.vertexId = 0;
    GalerkinRadianceMethod.writeFormatted("%s", "\tcoord Coordinate {\n\t  point [ ");
    GalerkinRadianceMethod.galerkinState.topCluster.traverseAllLeafElements(GalerkinRadianceMethod.writeVertexCoords);
    GalerkinRadianceMethod.writeFormatted("%s", " ] ");
    GalerkinRadianceMethod.writeFormatted("%s", "\n\t}\n");
  }

  private static writeVertexColor(color: ColorRgbMutable): void {
    if (color === null) {
      return;
    }
    if (GalerkinRadianceMethod.numberOfWrites > 0) {
      GalerkinRadianceMethod.writeFormatted("%s", ", ");
    }
    GalerkinRadianceMethod.numberOfWrites++;
    if (GalerkinRadianceMethod.numberOfWrites % 4 === 0) {
      GalerkinRadianceMethod.writeFormatted("%s", "\n\t  ");
    }
    GalerkinRadianceMethod.writeFormatted("%.3g %.3g %.3g", color.r, color.g, color.b);
    GalerkinRadianceMethod.vertexId++;
  }

  private static writeVertexColors(element: Element): void {
    if (!(element instanceof GalerkinElement)) {
      return;
    }
    const galerkinElement = element as GalerkinElement;
    if (galerkinElement.getPatch() === null) {
      return;
    }

    const vertexRadiosity: ColorRgbMutable[] = [new ColorRgbMutable(), new ColorRgbMutable(), new ColorRgbMutable(), new ColorRgbMutable()];
    const numberOfVertices = galerkinElement.getPatch()!.numberOfVertices;
    if (numberOfVertices === 3) {
      vertexRadiosity[0] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 0.0, 0.0);
      vertexRadiosity[1] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 1.0, 0.0);
      vertexRadiosity[2] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 0.0, 1.0);
    }
    else {
      vertexRadiosity[0] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 0.0, 0.0);
      vertexRadiosity[1] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 1.0, 0.0);
      vertexRadiosity[2] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 1.0, 1.0);
      vertexRadiosity[3] = GalerkinBasis.radianceAtPoint(galerkinElement, galerkinElement.getRadiance(), 0.0, 1.0);
    }

    if (GalerkinRadianceMethod.galerkinState.useAmbientRadiance !== 0) {
      const reflectivity = galerkinElement.getGalerkinState().topLevelElement(galerkinElement.getPatch()!).getRd();
      const ambient = new ColorRgbMutable();
      ambient.scalarProduct(reflectivity, GalerkinRadianceMethod.galerkinState.ambientRadiance);
      for (let i = 0; i < numberOfVertices; i++) {
        vertexRadiosity[i]!.add(vertexRadiosity[i]!, ambient);
      }
    }

    for (let i = 0; i < numberOfVertices; i++) {
      const col = new ColorRgbMutable();
      ToneMap.radianceToRgb(
        vertexRadiosity[i]!,
        col,
        GalerkinRadianceMethod.galerkinState.toneMapOptions as ToneMappingContext,
      );
      GalerkinRadianceMethod.writeVertexColor(col);
    }
  }

  private static writeVertexColorsTopCluster(): void {
    if (GalerkinRadianceMethod.galerkinState.topCluster === null) {
      return;
    }
    GalerkinRadianceMethod.vertexId = 0;
    GalerkinRadianceMethod.numberOfWrites = 0;
    GalerkinRadianceMethod.writeFormatted("%s", "\tcolor Color {\n\t  color [ ");
    GalerkinRadianceMethod.galerkinState.topCluster.traverseAllLeafElements(GalerkinRadianceMethod.writeVertexColors);
    GalerkinRadianceMethod.writeFormatted("%s", " ] ");
    GalerkinRadianceMethod.writeFormatted("%s", "\n\t}\n");
  }

  private static writeColors(renderOptions: RendererConfiguration): void {
    if (renderOptions === null) {
      return;
    }
    if (!renderOptions.smoothShading) {
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "", "I assume you want a smooth shaded model ...");
    }
    GalerkinRadianceMethod.writeFormatted("\tcolorPerVertex %s\n", "TRUE");
    GalerkinRadianceMethod.writeVertexColorsTopCluster();
  }

  private static writeCoordIndex(index: number): void {
    GalerkinRadianceMethod.numberOfWrites++;
    if (GalerkinRadianceMethod.numberOfWrites % 20 === 0) {
      GalerkinRadianceMethod.writeFormatted("%s", "\n\t  ");
    }
    GalerkinRadianceMethod.writeFormatted("%d ", index);
  }

  private static writeCoordIndices(element: Element): void {
    if (!(element instanceof GalerkinElement)) {
      return;
    }
    const galerkinElement = element as GalerkinElement;
    if (galerkinElement.getPatch() === null) {
      return;
    }
    for (let i = 0; i < galerkinElement.getPatch()!.numberOfVertices; i++) {
      GalerkinRadianceMethod.writeCoordIndex(GalerkinRadianceMethod.vertexId);
      GalerkinRadianceMethod.vertexId++;
    }
    GalerkinRadianceMethod.writeCoordIndex(-1);
  }

  private static writeCoordIndicesTopCluster(): void {
    if (GalerkinRadianceMethod.galerkinState.topCluster === null) {
      return;
    }
    GalerkinRadianceMethod.vertexId = 0;
    GalerkinRadianceMethod.numberOfWrites = 0;
    GalerkinRadianceMethod.writeFormatted("%s", "\tcoordIndex [ ");
    GalerkinRadianceMethod.galerkinState.topCluster.traverseAllLeafElements(GalerkinRadianceMethod.writeCoordIndices);
    GalerkinRadianceMethod.writeFormatted("%s", " ]\n");
  }
}
