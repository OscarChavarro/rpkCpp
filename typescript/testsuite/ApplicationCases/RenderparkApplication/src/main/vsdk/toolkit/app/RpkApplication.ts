import { OptionsGroupCore } from "./options/OptionsGroupCore";
import { GalerkinRadianceMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/GalerkinRadianceMethod";
import { ClusterCreationStrategy } from "rpk-base/dist/vsdk/toolkit/galerkin/processing/ClusterCreationStrategy";
import { ParseRuntimeContext } from "rpk-base/dist/vsdk/toolkit/io/context/ParseRuntimeContext";
import { MgfRpkSceneBuilder } from "rpk-base/dist/vsdk/toolkit/io/mgfRpk/MgfRpkSceneBuilder";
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
import { PatchClusterOctreeNode } from "rpk-base/dist/vsdk/toolkit/scene/PatchClusterOctreeNode";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { Vertex } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Vertex";
import { VertexCompareFlags } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/VertexCompareFlags";
import { FerwerdaToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap";
import { LightnessToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/LightnessToneMap";
import { RevisedTumblinRushmeierToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap";
import { ToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { TumblinRushmeierToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap";
import { WardToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/WardToneMap";
import { RendererConfiguration } from "rpk-base/dist/vsdk/toolkit/material/RendererConfiguration";
import { Material } from "rpk-base/dist/vsdk/toolkit/material/Material";
import { MgfParserLoader } from "rpk-base/dist/vsdk/toolkit/io/mgf/MgfParserLoader";
import { GalerkinIterationMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/GalerkinIterationMethod";
import { RadianceMethodAlgorithm } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethodAlgorithm";
import { SharedMemorySupport } from "vitral/dist/java/concurrent/SharedMemorySupport";
import { SharedArrayAllocator } from "vitral/dist/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "vitral/dist/vsdk/toolkit/common/memoryManagement/SharedRegion";
import { Batch } from "./Batch";
import { Radiance } from "./Radiance";
import { Raytrace } from "./Raytrace";
import { SceneBuilder } from "./SceneBuilder";

export class RpkApplication {
  private static readonly DEFAULT_MONOCHROME = false;
  private static readonly defaultMaterial = new Material(
    "(default)",
    null as unknown as any,
    null as unknown as any,
    false
  );
  private imageOutputWidth: number;
  private imageOutputHeight: number;
  private scene: Scene;
  private mgfContext: ParseRuntimeContext;
  private mgfSceneBuilder: MgfRpkSceneBuilder;
  private selectedRadianceMethod: RadianceMethod | null;
  private selectedToneMap: ToneMap | null;
  private toneMapOptions: ToneMappingContext;
  private renderOptions: RendererConfiguration;
  private rayTracer: RayTracer | null;
  private glutDebugEnabled: boolean;

  public constructor(epsilon: number) {
    this.imageOutputWidth = 0;
    this.imageOutputHeight = 0;
    this.selectedRadianceMethod = null;
    this.selectedToneMap = null;
    this.toneMapOptions = new ToneMappingContext(epsilon);
    this.rayTracer = null;
    this.glutDebugEnabled = false;

    this.scene = new Scene();
    this.mgfContext = new ParseRuntimeContext();
    this.mgfSceneBuilder = new MgfRpkSceneBuilder(RpkApplication.defaultMaterial, epsilon);
    this.renderOptions = new RendererConfiguration();
  }

  /**
  Global initializations
  */
  private static mainInitApplication(): void {
    // Default vertex compare flags: both location and normal is relevant. Two
    // vertices without normal, but at the same location, are to be considered
    // different
    Vertex.setCompareFlags(VertexCompareFlags.VERTEX_COMPARE_LOCATION | VertexCompareFlags.VERTEX_COMPARE_NORMAL);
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
  Processes command line arguments
  */
  private mainParseOptions(
    argc: number[],
    argv: string[],
    rayTracerName: string[],
    toneMapName: string[],
    stochasticRelaxationState: StochasticRelaxation,
    elementHierarchyState: ElementHierarchyState,
    stochasticRadiosityBasisState: StochasticRadiosityBasisState,
    photonMapState: PhotonMapState,
    photonMapConfig: PhotonMapConfig,
    rayMatterState: RayMatterState,
    bidirectionalPathState: BidirectionalPathTracingState,
    stochasticRayTracingState: StochasticRayTracingState,
    epsilon: number
  ): void {
    const widthRef = [this.imageOutputWidth];
    const heightRef = [this.imageOutputHeight];
    const glutDebugRef = [this.glutDebugEnabled];

    OptionsGroupCore.parse(
      argc,
      argv,
      this.mgfContext,
      this.scene,
      this.renderOptions,
      this.toneMapOptions,
      widthRef,
      heightRef,
      glutDebugRef,
      toneMapName, epsilon
    );
    this.imageOutputWidth = widthRef[0]!;
    this.imageOutputHeight = heightRef[0]!;
    this.glutDebugEnabled = glutDebugRef[0]!;

    const selectedMethodRef = [this.selectedRadianceMethod] as Array<RadianceMethod | null>;
    Radiance.radianceParseOptions(
      argc,
      argv,
      selectedMethodRef,
      stochasticRelaxationState,
      elementHierarchyState,
      stochasticRadiosityBasisState,
      photonMapState,
      photonMapConfig,
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState
    );
    this.selectedRadianceMethod = selectedMethodRef[0]!;

    Raytrace.rayTraceParseOptions(argc, argv, rayTracerName);

    Batch.generalParseOptions(argc, argv);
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
    const galerkinState = GalerkinRadianceMethod.galerkinState;
    const threads = galerkinState.numberOfThreads;
    if (this.selectedRadianceMethod.className === RadianceMethodAlgorithm.GALERKIN) {
      return galerkinState.galerkinIterationMethod === GalerkinIterationMethod.PARALLEL_JACOBI && threads !== 1;
    }
    return this.selectedRadianceMethod.className === RadianceMethodAlgorithm.RANDOM_WALK && threads > 1;
  }

  private mainCreateOffscreenCanvasWindow(): void {
    // Set correct outputImageWidth and outputImageHeight for the camera
    if (this.scene.camera !== null) {
      this.scene.camera.xSize = this.imageOutputWidth;
      this.scene.camera.ySize = this.imageOutputHeight;
    }
  }

  private executeRendering(
    rayTracerName: string,
    rayMatterState: RayMatterState,
    bidirectionalPathState: BidirectionalPathTracingState,
    stochasticRayTracingState: StochasticRayTracingState,
    lightList: Array<LightList | null>,
    epsilon: number
  ): void {
    // Create the window in which to render (canvas window)
    this.mainCreateOffscreenCanvasWindow();

    stochasticRayTracingState.randomWalkFinalThreads = GalerkinRadianceMethod.galerkinState.numberOfThreads;
    this.rayTracer = Raytrace.rayTraceCreate(
      this.scene,
      this.toneMapOptions,
      rayTracerName,
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState,
      lightList
    );

    Batch.batchExecuteRadianceSimulation(this.scene, this.selectedRadianceMethod, this.rayTracer, this.toneMapOptions, this.renderOptions, epsilon);
  }

  private static freeMemory(mgfContext: ParseRuntimeContext, mgfSceneBuilder: MgfRpkSceneBuilder): void {
    mgfSceneBuilder.freeModel();
    MgfParserLoader.mgfFreeMemory(mgfContext);
    GalerkinRadianceMethod.freeMemory();
    PatchClusterOctreeNode.deleteCachedGeometries();
    ClusterCreationStrategy.freeClusterElements();
  }

  /**
  Runs the program for the given command line
  */
  public entryPoint(argc: number, argv: string[], epsilon: number): number {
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
    const rayTracerName = ["none"];
    const initializationToneMapName = ["Lightness"];
    const renderToneMapName = ["Lightness"];
    const argcRef = [argc];
    this.mainParseOptions(
      argcRef,
      argv,
      rayTracerName,
      renderToneMapName,
      stochasticRelaxationState,
      elementHierarchyState,
      stochasticRadiosityBasisState,
      photonMapState,
      photonMapConfig,
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState, epsilon
    );

    // 3. Load scene elements from MGF file
    this.mgfContext.monochrome = RpkApplication.DEFAULT_MONOCHROME;
    this.mgfContext.parserConfig.monochrome = RpkApplication.DEFAULT_MONOCHROME;
    this.mgfContext.materialState.setInitialMaterial(RpkApplication.defaultMaterial.getName(), RpkApplication.defaultMaterial.isSided());
    this.mgfContext.currentMaterial = this.mgfContext.materialState.currentMaterial;
    this.mgfContext.parserConfig.setColorSpace(this.toneMapOptions.getColorSpace());
    this.selectToneMapByName(initializationToneMapName[0]!); // Note this is used for basic Galerkin model initialization
    if (this.workersAttachSceneIndex()) {
      // Built in shared memory, so that the workers attach it (same values,
      // so the same queries as a heap index)
      this.scene.setQueryArrayAllocator(new SharedArrayAllocator(new SharedRegion()));
    }
    SceneBuilder.sceneBuilderCreateModel(argcRef, argv, this.mgfContext, this.mgfSceneBuilder, this.selectedRadianceMethod, this.scene, this.toneMapOptions, epsilon);
    this.selectToneMapByName(renderToneMapName[0]!);

    // 4. Run main radiosity simulation and export result
    this.executeRendering(
      rayTracerName[0]!,
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState,
      lightList, epsilon
    );

    // X. Interactive visual debug GUI tool (JOGL + Swing)
    if (this.glutDebugEnabled) {
      process.stderr.write("Glut debug tools are not available in the TypeScript build (render without OpenGL).\n");
    }

    // 5. Free used memory
    RpkApplication.freeMemory(this.mgfContext, this.mgfSceneBuilder);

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
