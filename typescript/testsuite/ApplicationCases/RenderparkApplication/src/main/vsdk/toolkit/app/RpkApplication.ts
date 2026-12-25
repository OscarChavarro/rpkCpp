import { DiscontinuityMeshingRadianceMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod";
import { GalerkinRadianceMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/GalerkinRadianceMethod";
import { MgfReaderConfiguration } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration";
import { MgfRpkSceneBuilder } from "rpk-base/dist/vsdk/toolkit/scene/builder/MgfRpkSceneBuilder";
import { BidirectionalPathTracingState } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState";
import { LightList } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList";
import { RayTracer } from "rpk-base/dist/vsdk/toolkit/raycasting/common/RayTracer";
import { PhotonMapConfig } from "rpk-base/dist/vsdk/toolkit/raycasting/photonMap/PhotonMapConfig";
import { PhotonMapState } from "rpk-base/dist/vsdk/toolkit/raycasting/photonMap/PhotonMapState";
import { RayMatterState } from "rpk-base/dist/vsdk/toolkit/raycasting/simple/RayMatterState";
import { ElementHierarchyState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState";
import { StochasticRadiosityBasisState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityBasisState";
import { StochasticRayTracingState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState";
import { StochasticRelaxation } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation";
import { PatchClusterOctreeNode } from "rpk-base/dist/vsdk/toolkit/scene/builder/PatchClusterOctreeNode";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { RpkVertex } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/RpkVertex";
import { VertexCompareFlags } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/VertexCompareFlags";
import { FerwerdaToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap";
import { LightnessToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/LightnessToneMap";
import { RevisedTumblinRushmeierToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap";
import { ToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { TumblinRushmeierToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap";
import { WardToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/WardToneMap";
import { RpkConfiguration } from "rpk-base/dist/vsdk/toolkit/options/RpkConfiguration";
import { GalerkinIterationMethod } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinIterationMethod";
import { RadianceMethodAlgorithm } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethodAlgorithm";
import { SharedMemorySupport } from "@vitral/base/java/concurrent/SharedMemorySupport";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import { Batch } from "./Batch";
import { Radiance } from "./Radiance";
import { Raytrace } from "./Raytrace";
import { SceneBuilder } from "./SceneBuilder";
import { GeneralOptions } from "./options/GeneralOptions";
import { RpkCommandLine } from "./options/RpkCommandLine";

export class RpkApplication {
  private static readonly INITIAL_TONE_MAP_NAME = "Lightness";
  // MGF initial material context: faces read before any material is
  // selected get no material (a null PhongMaterial)
  private static readonly INITIAL_MATERIAL_NAME = "(default)";
  private static readonly INITIAL_MATERIAL_SIDED = false;
  private imageOutputWidth: number;
  private imageOutputHeight: number;
  private scene: Scene;
  private mgfConfiguration: MgfReaderConfiguration;
  private mgfSceneBuilder: MgfRpkSceneBuilder;
  private selectedRadianceMethod: RadianceMethod | null;
  private selectedToneMap: ToneMap | null;
  private toneMapOptions: ToneMappingContext;
  private renderOptions: RpkConfiguration;
  private rayTracer: RayTracer | null;
  private commandLine: RpkCommandLine;

  public constructor(epsilon: number) {
    this.imageOutputWidth = 0;
    this.imageOutputHeight = 0;
    this.selectedRadianceMethod = null;
    this.selectedToneMap = null;
    this.toneMapOptions = new ToneMappingContext(epsilon);
    this.rayTracer = null;
    this.commandLine = new RpkCommandLine();

    this.scene = new Scene();
    this.mgfConfiguration = new MgfReaderConfiguration();
    this.mgfSceneBuilder = new MgfRpkSceneBuilder(epsilon);
    this.renderOptions = new RpkConfiguration();
  }

  /**
  Global initializations
  */
  private static mainInitApplication(): void {
    // Default vertex compare flags: both location and normal is relevant. Two
    // vertices without normal, but at the same location, are to be considered
    // different
    RpkVertex.setCompareFlags(VertexCompareFlags.VERTEX_COMPARE_LOCATION | VertexCompareFlags.VERTEX_COMPARE_NORMAL);
  }

  private selectToneMapByName(name: string): void {
    let newMap: ToneMap;

    if (name === "TumblinRushmeier") {
      newMap = new TumblinRushmeierToneMap();
    }
    else if (name === "Ward") {
      newMap = new WardToneMap();
    }
    else if (name === "RevisedTR") {
      newMap = new RevisedTumblinRushmeierToneMap();
    }
    else if (name === "Ferwerda") {
      newMap = new FerwerdaToneMap();
    }
    else {
      newMap = new LightnessToneMap();
    }

    this.selectedToneMap = newMap;
    ToneMap.setActiveToneMap(this.selectedToneMap);
    newMap.init(this.toneMapOptions);
  }

  /**
  Sets the options of the command line into the model and the states of
  the methods
  */
  private applyOptions(
    epsilon: number,
    stochasticRelaxationState: StochasticRelaxation,
    elementHierarchyState: ElementHierarchyState,
    stochasticRadiosityBasisState: StochasticRadiosityBasisState,
    photonMapState: PhotonMapState,
    photonMapConfig: PhotonMapConfig,
    rayMatterState: RayMatterState,
    bidirectionalPathState: BidirectionalPathTracingState,
    stochasticRayTracingState: StochasticRayTracingState
  ): void {
    const general = this.commandLine.getGeneralOptions();
    this.mgfConfiguration.setSingleSided(general.isForceOneSided());
    this.mgfConfiguration.setLightQuarterCircleDivs(general.getLightQuarterCircleDivs());
    this.mgfConfiguration.setReflectorQuarterCircleDivs(general.getReflectorQuarterCircleDivs());
    this.mgfSceneBuilder.getMaterialConverter().setMonochrome(general.isMonochrome());
    this.scene.setAccelerationMethod(general.getSceneAcceleration());
    this.imageOutputWidth = general.getWidth();
    this.imageOutputHeight = general.getHeight();

    this.commandLine.getRenderOptions().applyTo(this.renderOptions);
    this.commandLine.getToneMapOptions().applyTo(this.toneMapOptions, epsilon);
    this.commandLine.getCameraOptions().applyTo(this.scene.camera!, this.imageOutputWidth, this.imageOutputHeight);

    this.selectedRadianceMethod = Radiance.createRadianceMethod(
      general.getRadianceMethod(),
      stochasticRelaxationState,
      elementHierarchyState,
      stochasticRadiosityBasisState,
      photonMapState,
      photonMapConfig
    );
    switch (general.getRadianceMethod()) {
      case GeneralOptions.DISCONTINUITY_MESHING:
        (this.selectedRadianceMethod as DiscontinuityMeshingRadianceMethod).setConfiguration(
          this.commandLine.getDiscontinuityMeshingOptions().createConfiguration(general.getThreads()));
        break;
      case GeneralOptions.STOCHASTIC_JACOBI:
        this.commandLine.getStochasticJacobiOptions().applyTo(stochasticRelaxationState, elementHierarchyState);
        break;
      case GeneralOptions.RANDOM_WALK:
        this.commandLine.getRandomWalkOptions().applyTo(stochasticRelaxationState);
        break;
      case GeneralOptions.PHOTON_MAP:
        this.commandLine.getPhotonMapOptions().applyTo(photonMapState);
        break;
      default: {
        // The solver chooses its gathering strategy from --galerkin-clustering when initialized
        const galerkinState = (this.selectedRadianceMethod as GalerkinRadianceMethod).getSolver().getState();
        galerkinState.setNumberOfThreads(general.getThreads());
        this.commandLine.getGalerkinOptions().applyTo(galerkinState);
        break;
      }
    }

    switch (general.getRaytracingMethod()) {
      case GeneralOptions.RAY_MATTING:
        this.commandLine.getRayMattingOptions().applyTo(rayMatterState);
        break;
      case GeneralOptions.STOCHASTIC_RAYTRACING:
        this.commandLine.getStochasticRaytracingOptions().applyTo(stochasticRayTracingState);
        break;
      case GeneralOptions.BIDIRECTIONAL_PATH_TRACING:
        this.commandLine.getBidirectionalPathTracingOptions().applyTo(bidirectionalPathState);
        break;
      default:
        break;
    }
    stochasticRayTracingState.randomWalkFinalThreads = general.getThreads();
  }

  /**
  TypeScript adaptation: true when worker threads may attach the scene index
  (parallel Jacobi over several threads, or the parallel Random Walk final
  tracing; see RefinementWorkers and RandomWalkFinalTracingWorkers), so that
  it is built in shared memory
  */
  private workersAttachSceneIndex(): boolean {
    if (!SharedMemorySupport.isAvailable() || this.selectedRadianceMethod === null) {
      return false;
    }
    const threads = this.commandLine.getGeneralOptions().getThreads();
    if (this.selectedRadianceMethod.className === RadianceMethodAlgorithm.GALERKIN) {
      const galerkinState = (this.selectedRadianceMethod as GalerkinRadianceMethod).getSolver().getState();
      return galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.PARALLEL_JACOBI
        && galerkinState.getNumberOfThreads() !== 1;
    }
    return this.selectedRadianceMethod.className === RadianceMethodAlgorithm.RANDOM_WALK && threads > 1;
  }

  private mainCreateOffscreenCanvasWindow(): void {
    // Set correct outputImageWidth and outputImageHeight for the camera
    if (this.scene.camera !== null) {
      this.scene.camera.updateViewportResize(this.imageOutputWidth, this.imageOutputHeight);
    }
  }

  private executeRendering(
    rayMatterState: RayMatterState,
    bidirectionalPathState: BidirectionalPathTracingState,
    stochasticRayTracingState: StochasticRayTracingState,
    lightList: Array<LightList | null>,
    epsilon: number
  ): void {
    // Create the window in which to render (canvas window)
    this.mainCreateOffscreenCanvasWindow();

    this.rayTracer = Raytrace.rayTraceCreate(
      this.scene,
      this.toneMapOptions,
      this.commandLine.getGeneralOptions().getRaytracerName(),
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState,
      lightList
    );

    Batch.batchExecuteRadianceSimulation(
      this.scene,
      this.selectedRadianceMethod,
      this.rayTracer,
      this.toneMapOptions,
      this.renderOptions,
      this.commandLine.getBatchOptions(),
      epsilon
    );
  }

  private static freeMemory(mgfSceneBuilder: MgfRpkSceneBuilder): void {
    mgfSceneBuilder.freeModel();
    PatchClusterOctreeNode.deleteCachedGeometries();
  }

  /**
  Runs the program for the given command line
  */
  public entryPoint(argv: string[], epsilon: number): number {
    // 1. Default empty scene
    RpkApplication.mainInitApplication();

    const rayMatterState = new RayMatterState();
    const bidirectionalPathState = new BidirectionalPathTracingState();
    const stochasticRayTracingState = new StochasticRayTracingState();
    const stochasticRelaxationState = new StochasticRelaxation();
    const elementHierarchyState = new ElementHierarchyState();
    const stochasticRadiosityBasisState = new StochasticRadiosityBasisState();
    const photonMapState = new PhotonMapState();
    const photonMapConfig = new PhotonMapConfig();
    const lightList: Array<LightList | null> = [null];
    StochasticRelaxation.setActiveState(stochasticRelaxationState);
    ElementHierarchyState.setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState.setActiveState(stochasticRadiosityBasisState);

    // 2. Set model elements from command line options
    const exitCode = this.commandLine.parse(argv, epsilon);
    if (exitCode !== null) {
      return exitCode;
    }
    this.applyOptions(
      epsilon,
      stochasticRelaxationState,
      elementHierarchyState,
      stochasticRadiosityBasisState,
      photonMapState,
      photonMapConfig,
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState
    );
    const general = this.commandLine.getGeneralOptions();
    const renderToneMapName = this.commandLine.getToneMapOptions().getToneMapName();

    // 3. Load scene elements from MGF file
    this.mgfConfiguration.setInitialMaterial(RpkApplication.INITIAL_MATERIAL_NAME, RpkApplication.INITIAL_MATERIAL_SIDED);
    this.mgfSceneBuilder.getMaterialConverter().setColorSpace(this.toneMapOptions.getColorSpace());
    this.selectToneMapByName(RpkApplication.INITIAL_TONE_MAP_NAME);
    if (this.workersAttachSceneIndex()) {
      // Built in shared memory, so that the workers attach it (same values,
      // so the same queries as a heap index)
      this.scene.setQueryArrayAllocator(new SharedArrayAllocator(new SharedRegion()));
    }
    SceneBuilder.sceneBuilderCreateModel(
      this.commandLine.getSceneFile(),
      general.createBackground(),
      this.mgfConfiguration,
      this.mgfSceneBuilder,
      this.selectedRadianceMethod,
      this.scene,
      this.toneMapOptions,
      epsilon
    );
    this.selectToneMapByName(renderToneMapName);

    // 4. Run main radiosity simulation and export result
    this.executeRendering(
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState,
      lightList, epsilon
    );

    // 5. Free used memory
    RpkApplication.freeMemory(this.mgfSceneBuilder);

    if (this.rayTracer !== null) {
      this.rayTracer.terminate();
      this.rayTracer = null;
    }
    if (lightList[0] !== null) {
      lightList[0] = null;
    }

    return 0;
  }
}
