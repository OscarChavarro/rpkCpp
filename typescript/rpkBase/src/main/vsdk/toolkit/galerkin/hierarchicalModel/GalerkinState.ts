import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { RenderRayStatistics } from "@vitral/base/vsdk/toolkit/common/statistics/RenderRayStatistics";
import { BoxCubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule";
import { CubatureDegree } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureDegree";
import { CubatureFamily } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily";
import type { CubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule";
import { QuadrilateralCubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule";
import { TriangleCubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import type { RpkElement } from "../../environment/geometry/elements/RpkElement";
import type { Patch } from "../../environment/geometry/elements/Patch";
import type { DirectPotentialTable } from "../../scene/DirectPotentialTable";
import type { RadianceElementTable } from "../../scene/RadianceElementTable";
import type { SceneRadiometry } from "../../scene/SceneRadiometry";
import { GalerkinBasisType } from "../configuration/GalerkinBasisType";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy";
import { FormFactorWorkspace } from "./FormFactorWorkspace";
import type { ScratchVisibilityWorkspace } from "./ScratchVisibilityWorkspace";
import type { ArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/ArrayAllocator";
import { GalerkinLinkListTable } from "./GalerkinLinkListTable";
import { HeapArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator";
import { GalerkinElement } from "./GalerkinElement";
import { GalerkinElementTable } from "./GalerkinElementTable";
import { GalerkinLinkTable } from "./GalerkinLinkTable";
import { GalerkinErrorNorm } from "../configuration/GalerkinErrorNorm";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinShaftCullMode } from "../shaftCulling/GalerkinShaftCullMode";
import { ShaftCullStrategy } from "../shaftCulling/ShaftCullStrategy";

export class GalerkinState {
  public iterationNumber: number;
  public hierarchical: boolean;
  public importanceDriven: number;
  public clustered: number;
  public galerkinIterationMethod: GalerkinIterationMethod;
  public numberOfThreads: number; // Threads of PARALLEL_JACOBI; 0 for one per online processor
  public lazyLinking: number;
  public exactVisibility: number;
  public multiResolutionVisibility: number;
  public useConstantRadiance: number;
  public useAmbientRadiance: number;
  public constantRadiance: ColorRgbMutable;
  public ambientRadiance: ColorRgbMutable;
  public shaftCullMode: GalerkinShaftCullMode;

  public topCluster: GalerkinElement | null;

  public errorNorm: GalerkinErrorNorm;
  public relMinElemArea: number;
  public relLinkErrorThreshold: number;

  // Cached once per refineInteractions() call so hierarchic refinement does not
  // repeat the same radiometry lookups and error-threshold arithmetic for every interaction
  public refinementMinimumArea: number;
  public refinementRadianceErrorThreshold: number;
  public refinementPowerErrorThresholdNumerator: number;
  public refinementMaxDirectPotential: number;

  public basisType: GalerkinBasisType;
  public clusteringStrategy: GalerkinClusteringStrategy;

  // Scratch offscreen renderer of the serial solver for the Z-visibility
  // clustering strategy (parallel Jacobi workers have their own)
  public scratchVisibilityWorkspace: ScratchVisibilityWorkspace | null;
  public scratchFrameBufferSize: number;

  public lastClock: bigint;
  public cpuSeconds: number;

  public shaftCullStrategy: ShaftCullStrategy;
  public toneMapOptions: ToneMappingContext | null;

  // Shadow rays of the solve; declared before the workspace that counts into it
  private readonly shadowStatistics = new RenderRayStatistics();
  private sceneRadiometry: SceneRadiometry | null = null; // Not owned
  private directPotentials: DirectPotentialTable | null = null; // Not owned

  // Form factor scratch owned by the solver
  public readonly formFactorWorkspace = new FormFactorWorkspace(this.shadowStatistics);

  private static readonly DEFAULT_GAL_HIERARCHICAL = true;
  private static readonly DEFAULT_GAL_ITERATION_METHOD = GalerkinIterationMethod.JACOBI;
  private static readonly DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
  private static readonly DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD = 1e-5;
  private static readonly DEFAULT_GAL_IMPORTANCE_DRIVEN = false;
  private static readonly DEFAULT_GAL_CLUSTERED = true;
  private static readonly DEFAULT_GAL_LAZY_LINKING = true;
  private static readonly DEFAULT_GAL_AMBIENT_RADIANCE = false;
  private static readonly DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree.DEGREE_5;
  private static readonly DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
  private static readonly DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree.DEGREE_4;
  private static readonly DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
  private static readonly DEFAULT_GAL_CLUSTERING_STRATEGY = GalerkinClusteringStrategy.ISOTROPIC;
  private static readonly DEFAULT_GAL_SHAFT_CULL_MODE = GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING;
  private static readonly DEFAULT_GAL_ERROR_NORM = GalerkinErrorNorm.POWER_ERROR;
  private static readonly DEFAULT_GAL_BASIS_TYPE = GalerkinBasisType.GALERKIN_LINEAR;
  private static readonly DEFAULT_GAL_CONSTANT_RADIANCE = false;
  private static readonly DEFAULT_GAL_EXACT_VISIBILITY = true;
  private static readonly DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY = false;
  private static readonly DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS = 200;
  private static readonly DEFAULT_GAL_SHAFT_CULL_STRATEGY = ShaftCullStrategy.OVERLAP_OPEN;
  private static readonly DEFAULT_GAL_ITERATION_NOT_INITIALIZED = -1;

  // Cubature rules for computing form factors: receiver and source rules
  // per patch shape, and the rule over the bounding box of a cluster
  private readonly receiverTriangleCubatureRule: TriangleCubatureRule;
  private readonly receiverQuadCubatureRule: QuadrilateralCubatureRule;
  private readonly sourceTriangleCubatureRule: TriangleCubatureRule;
  private readonly sourceQuadCubatureRule: QuadrilateralCubatureRule;
  private readonly clusterRule: BoxCubatureRule;

  // The scene's table of top-level elements, bound when the method is initialized
  private radianceElements: RadianceElementTable | null = null;
  private elements: GalerkinElementTable | null = null;
  private links: GalerkinLinkTable | null = null;
  private linkLists: GalerkinLinkListTable | null = null;
  // Where the tables are allocated: null for the heap (HeapArrayAllocator);
  // a SharedArrayAllocator for parallel Jacobi (RefinementWorkers)
  private arrayAllocator: ArrayAllocator | null = null;

  /**
  Sets where the tables of the solve are allocated (null: the heap); only
  before they exist (the first element)
  */
  public setArrayAllocator(allocator: ArrayAllocator | null): void {
    if (this.elements !== null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "GalerkinState::setArrayAllocator", "The Galerkin tables already exist");
    }
    this.arrayAllocator = allocator;
  }

  /** True once the element table of the solve exists (prepareElements) */
  public hasElements(): boolean {
    return this.elements !== null;
  }

  public getArrayAllocator(): ArrayAllocator {
    return this.arrayAllocator ?? HeapArrayAllocator.getInstance();
  }

  /**
  TypeScript, parallel Jacobi worker (RefinementWorkers): the tables of the
  solve become the attached views of the owner's shared tables
  */
  public setAttachedTables(
    inElements: GalerkinElementTable,
    inLinks: GalerkinLinkTable,
    inLinkLists: GalerkinLinkListTable,
  ): void {
    this.elements = inElements;
    this.links = inLinks;
    this.linkLists = inLinkLists;
  }

  /**
  Creates the element table of the solve, with the radiance coefficients
  per element of the largest basis of the basis type, if it does not exist
  yet; called before an element is created. A table of another basis is
  replaced when it has no elements (with the link table), and is an error
  otherwise. The link list table is created with it. The tables are
  allocated through getArrayAllocator (the heap, or shared memory for
  parallel Jacobi, step 11.2 of the shared memory plan)
  */
  public prepareElements(): GalerkinElementTable {
    const coefficients = GalerkinState.basisSizeOf(this.basisType);
    if (this.elements !== null && this.elements.getCoefficientsPerElement() === coefficients) {
      return this.elements;
    }
    if (this.elements !== null) {
      if (this.elements.getNumberOfLiveElements() > 0) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "GalerkinState::prepareElements", "Basis type changed while Galerkin elements exist");
      }
      this.links = null;
      this.linkLists = null;
    }
    this.elements = new GalerkinElementTable(coefficients, this.getArrayAllocator());
    this.linkLists = new GalerkinLinkListTable(this.getArrayAllocator());
    return this.elements;
  }

  /** The element table of the solve (see prepareElements) */
  public getElements(): GalerkinElementTable {
    return this.elements!;
  }

  /**
  Creates the link table of the solve, with the coefficients per link of
  the basis type, over the element table (prepareElements); called when the
  method is initialized, before any link exists (a table of the same basis
  over the same element table is kept)
  */
  public prepareLinks(): void {
    const elementTable = this.prepareElements();
    const coefficients = GalerkinState.coefficientsPerLink(this.basisType);
    if (this.links !== null && this.links.getCoefficientsPerLink() === coefficients
      && this.links.getElements() === elementTable) {
      return;
    }
    this.links = new GalerkinLinkTable(coefficients, elementTable, this.getArrayAllocator());
  }

  /** The link list table of the solve, created with the element table (prepareElements) */
  public getLinkLists(): GalerkinLinkListTable {
    return this.linkLists!;
  }

  /** The link table of the solve (see prepareLinks) */
  public getLinks(): GalerkinLinkTable {
    return this.links!;
  }

  /** Coefficients of the largest basis of the type */
  public static basisSizeOf(type: GalerkinBasisType): number {
    switch (type) {
      case GalerkinBasisType.GALERKIN_LINEAR:
        return 3;
      case GalerkinBasisType.GALERKIN_QUADRATIC:
        return 6;
      case GalerkinBasisType.GALERKIN_CUBIC:
        return 10;
      default:
        return 1;
    }
  }

  /** Coefficients of a link between two elements of the largest basis of the type */
  public static coefficientsPerLink(type: GalerkinBasisType): number {
    const basisSize = GalerkinState.basisSizeOf(type);
    return basisSize * basisSize;
  }

  public getReceiverTriangleCubatureRule(): CubatureRule {
    return this.receiverTriangleCubatureRule;
  }

  public getReceiverQuadCubatureRule(): CubatureRule {
    return this.receiverQuadCubatureRule;
  }

  public getSourceTriangleCubatureRule(): CubatureRule {
    return this.sourceTriangleCubatureRule;
  }

  public getSourceQuadCubatureRule(): CubatureRule {
    return this.sourceQuadCubatureRule;
  }

  public getClusterRule(): CubatureRule {
    return this.clusterRule;
  }

  /** Jacobi iterations, serial or parallel: both gather with the radiance of the previous iteration */
  public isJacobi(): boolean {
    return this.galerkinIterationMethod === GalerkinIterationMethod.JACOBI
      || this.galerkinIterationMethod === GalerkinIterationMethod.PARALLEL_JACOBI;
  }

  public getRadianceElements(): RadianceElementTable | null {
    return this.radianceElements;
  }

  public setRadianceElements(inRadianceElements: RadianceElementTable | null): void {
    this.radianceElements = inRadianceElements;
  }

  /**
  The scene's radiometric summary and direct potentials, bound when the
  method is initialized (null before): the refinement takes its thresholds
  and its potential error references from them
  */
  public getSceneRadiometry(): SceneRadiometry | null {
    return this.sceneRadiometry;
  }

  public setSceneRadiometry(inSceneRadiometry: SceneRadiometry | null): void {
    this.sceneRadiometry = inSceneRadiometry;
  }

  public getDirectPotentials(): DirectPotentialTable | null {
    return this.directPotentials;
  }

  public setDirectPotentials(inDirectPotentials: DirectPotentialTable | null): void {
    this.directPotentials = inDirectPotentials;
  }

  /** Shadow rays of the solve, with the ones the shadow cache answered */
  public getShadowStatistics(): RenderRayStatistics {
    return this.shadowStatistics;
  }

  /**
  Top-level element of a face, without checks (hot path); see
  GalerkinElement.fromPatch for the checked lookup
  */
  public topLevelElement(patch: Patch): GalerkinElement {
    return this.radianceElements!.get(patch.getFaceIndex()) as GalerkinElement;
  }

  /**
  Element bound to a face, of any radiance method, or null when no method is
  bound or the face has no element (checked lookup for tools)
  */
  public boundElement(patch: Patch | null): RpkElement | null {
    if (this.radianceElements === null || patch === null) {
      return null;
    }
    return this.radianceElements.get(patch.getFaceIndex());
  }

  public constructor() {
    this.receiverTriangleCubatureRule = new TriangleCubatureRule(GalerkinState.DEFAULT_GAL_RCV_CUBATURE_DEGREE, GalerkinState.DEFAULT_GAL_RCV_CUBATURE_FAMILY);
    this.receiverQuadCubatureRule = new QuadrilateralCubatureRule(GalerkinState.DEFAULT_GAL_RCV_CUBATURE_DEGREE, GalerkinState.DEFAULT_GAL_RCV_CUBATURE_FAMILY);
    this.sourceTriangleCubatureRule = new TriangleCubatureRule(GalerkinState.DEFAULT_GAL_SRC_CUBATURE_DEGREE, GalerkinState.DEFAULT_GAL_SRC_CUBATURE_FAMILY);
    this.sourceQuadCubatureRule = new QuadrilateralCubatureRule(GalerkinState.DEFAULT_GAL_SRC_CUBATURE_DEGREE, GalerkinState.DEFAULT_GAL_SRC_CUBATURE_FAMILY);
    this.clusterRule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);
    this.constantRadiance = new ColorRgbMutable();
    this.ambientRadiance = new ColorRgbMutable();
    this.topCluster = null;
    this.lastClock = 0n;
    this.cpuSeconds = 0.0;
    this.toneMapOptions = null;

    this.hierarchical = GalerkinState.DEFAULT_GAL_HIERARCHICAL;
    this.galerkinIterationMethod = GalerkinState.DEFAULT_GAL_ITERATION_METHOD;
    this.numberOfThreads = 0;
    this.relMinElemArea = GalerkinState.DEFAULT_GAL_REL_MIN_ELEM_AREA;
    this.relLinkErrorThreshold = GalerkinState.DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD;
    this.refinementMinimumArea = 0.0;
    this.refinementRadianceErrorThreshold = 0.0;
    this.refinementPowerErrorThresholdNumerator = 0.0;
    this.refinementMaxDirectPotential = 0.0;
    this.importanceDriven = GalerkinState.DEFAULT_GAL_IMPORTANCE_DRIVEN ? 1 : 0;
    this.clustered = GalerkinState.DEFAULT_GAL_CLUSTERED ? 1 : 0;
    this.lazyLinking = GalerkinState.DEFAULT_GAL_LAZY_LINKING ? 1 : 0;
    this.useAmbientRadiance = GalerkinState.DEFAULT_GAL_AMBIENT_RADIANCE ? 1 : 0;

    this.clusteringStrategy = GalerkinState.DEFAULT_GAL_CLUSTERING_STRATEGY;
    this.shaftCullMode = GalerkinState.DEFAULT_GAL_SHAFT_CULL_MODE;
    this.errorNorm = GalerkinState.DEFAULT_GAL_ERROR_NORM;
    this.basisType = GalerkinState.DEFAULT_GAL_BASIS_TYPE;
    this.useConstantRadiance = GalerkinState.DEFAULT_GAL_CONSTANT_RADIANCE ? 1 : 0;
    this.exactVisibility = GalerkinState.DEFAULT_GAL_EXACT_VISIBILITY ? 1 : 0;
    this.multiResolutionVisibility = GalerkinState.DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY ? 1 : 0;
    this.scratchFrameBufferSize = GalerkinState.DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS;
    this.scratchVisibilityWorkspace = null;
    this.iterationNumber = GalerkinState.DEFAULT_GAL_ITERATION_NOT_INITIALIZED;
    this.shaftCullStrategy = GalerkinState.DEFAULT_GAL_SHAFT_CULL_STRATEGY;
    this.toneMapOptions = null;

    // The form factor workspace sizes its per-node arrays for at most
    // MAXIMUM_CUBATURE_NODES nodes per rule
    const rules: CubatureRule[] = [
      this.receiverTriangleCubatureRule,
      this.receiverQuadCubatureRule,
      this.sourceTriangleCubatureRule,
      this.sourceQuadCubatureRule,
      this.clusterRule,
    ];
    for (const rule of rules) {
      if (rule.getNumberOfNodes() > FormFactorWorkspace.MAXIMUM_CUBATURE_NODES) {
        VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "GalerkinState",
          "A cubature rule has more nodes than the form factor workspace holds");
      }
    }
  }

  /**
  TypeScript, parallel Jacobi worker (RefinementWorkerInput): the options and
  scalar values of the state (its number, boolean and string fields, and the
  constant and ambient radiance), for a worker that does not parse the
  command line
  */
  public describeOptions(): { [key: string]: number | boolean | string | number[] } {
    const values: { [key: string]: number | boolean | string | number[] } = {};
    const fields = this as unknown as { [key: string]: unknown };
    for (const key of Object.keys(fields)) {
      const value = fields[key];
      if (typeof value === "number" || typeof value === "boolean" || typeof value === "string") {
        values[key] = value;
      }
    }
    values["constantRadiance"] = [this.constantRadiance.r, this.constantRadiance.g, this.constantRadiance.b];
    values["ambientRadiance"] = [this.ambientRadiance.r, this.ambientRadiance.g, this.ambientRadiance.b];
    return values;
  }

  /** The inverse of describeOptions, on a new state (its cubature rules are the constructor's) */
  public restoreOptions(values: { readonly [key: string]: unknown }): void {
    const fields = this as unknown as { [key: string]: unknown };
    for (const key of Object.keys(values)) {
      const value = values[key];
      if (typeof value === typeof fields[key]
        && (typeof value === "number" || typeof value === "boolean" || typeof value === "string")) {
        fields[key] = value;
      }
    }
    const constant = values["constantRadiance"] as number[];
    const ambient = values["ambientRadiance"] as number[];
    this.constantRadiance.set(constant[0]!, constant[1]!, constant[2]!);
    this.ambientRadiance.set(ambient[0]!, ambient[1]!, ambient[2]!);
  }
}
