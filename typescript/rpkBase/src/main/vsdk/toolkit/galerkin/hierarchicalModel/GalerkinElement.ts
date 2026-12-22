import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Matrix2x2 } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix2x2";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector2Dd";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { PatchRadiometry } from "../../environment/geometry/elements/PatchRadiometry";
import { CubatureDegree } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureDegree";
import { CubatureFamily } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily";
import { QuadrilateralCubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule";
import { TriangleCubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule";
import { ConvexPolygon } from "../../scene/ConvexPolygon";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { RpkElement } from "../../environment/geometry/elements/RpkElement";
import { ElementFlags } from "../../environment/geometry/elements/ElementFlags";
import { ElementTypes } from "../../environment/geometry/elements/ElementTypes";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { GalerkinBasis } from "./GalerkinBasis";
import { GalerkinBasisType } from "../configuration/GalerkinBasisType";
import { GalerkinElementRenderMode } from "../configuration/GalerkinElementRenderMode";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import type { GalerkinElementTable } from "./GalerkinElementTable";
import type { GalerkinLinkListTable } from "./GalerkinLinkListTable";
import { ColorRgbCell } from "../../common/color/ColorRgbCell";
import type { GalerkinState } from "./GalerkinState";
import { Interaction } from "./Interaction";
import { Double } from "@vitral/base/java/lang/Double";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

type Matrix2x2Quad = [Matrix2x2, Matrix2x2, Matrix2x2, Matrix2x2];
type QuadPoints = [Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd];
type OctPoints = [Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd, Vector3Dd];

export class GalerkinElement extends RpkElement {
  private static numberOfElements = 0;
  private static numberOfClusters = 0;

  // What stays in the handle: references and variable-length data, which
  // cannot be columns of a flat (shareable) table yet
  private patch: Patch | null; // The patch of a surface element (scene object)
  private geometry: RpkGeometry | null; // The geometry of a cluster element (scene object)
  private readonly galerkinState: GalerkinState;
  private readonly table: GalerkinElementTable; // The element table of galerkinState, where the row lives
  private readonly number: number; // The row of the element in the table
  // The link list table of galerkinState, where the list of the links of the
  // element lives (step 11.1e): when using a shooting algorithm, the links are
  // kept with the source element. When doing gathering, the links are kept
  // with the receiver element. TypeScript: null for an uncommitted element
  // (a parallel Jacobi worker's scratch sub-element, which has no links)
  private readonly linkLists: GalerkinLinkListTable | null;
  // Views of the colour cells of the row in the table, made once. As the C++
  // coefficient pointers, they cover all the coefficients of the row
  // (coefficientsPerElement), of which the first basis size are in use
  private radianceViews: ColorRgbCell[];
  private receivedRadianceViews: ColorRgbCell[];
  private unShotRadianceViews: ColorRgbCell[] | null; // Made when the row first gets un-shot radiance
  private edView: ColorRgbCell;
  private rdView: ColorRgbCell;

  /** Inner constructor: a sub-element of the solve (as C++) */
  public static readonly COMMITTED = 0;
  /**
  Inner constructor, TypeScript parallel Jacobi: a sub-element made by a
  thread during the refinement phase in its scratch table (not counted, id 0,
  no link list); the commit makes the committed one, in the serial order
  */
  public static readonly UNCOMMITTED = 1;
  /**
  Inner constructor, TypeScript parallel Jacobi worker: the handle of a row of
  the owner's table, attached read-only (nothing is written): its parent,
  patch and transform come from the columns and the parent's handle
  */
  public static readonly ATTACHED = 2;
  /**
  Inner constructor, TypeScript parallel Jacobi worker: the handle of a row of
  the owner's table for a top-level or cluster element, attached read-only;
  the worker then binds it to its scene object (attachSceneObject) and its
  parent (attachParentFromColumn)
  */
  public static readonly ATTACHED_SCENE_OBJECT = 3;

  private static readonly quadToParentTransformMatrix = GalerkinElement.buildQuadTransforms();
  private static readonly triangleToParentTransformMatrix = GalerkinElement.buildTriangleTransforms();

  private static buildQuadTransforms(): Matrix2x2Quad {
    return [
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5)
    ];
  }

  private static buildTriangleTransforms(): Matrix2x2Quad {
    return [
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
      new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
      new Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5)
    ];
  }

  /**
  The handle of a row reserved by the caller in the element table of the
  state (the regular sub-elements); the public forms reserve the row of a
  top-level or cluster element
  */
  public constructor(inGalerkinState: GalerkinState, inNumber: number);
  public constructor(inGalerkinState: GalerkinState, inNumber: number, inTable: GalerkinElementTable, inMode: number);
  public constructor(inPatch: Patch, inGalerkinState: GalerkinState);
  public constructor(inGeometry: RpkGeometry, inGalerkinState: GalerkinState);
  public constructor(
    first: GalerkinState | Patch | RpkGeometry,
    second: GalerkinState | number,
    inTable: GalerkinElementTable | null = null,
    inMode: number = GalerkinElement.COMMITTED,
  ) {
    super();
    const inner = typeof second === "number";
    const localGalerkinState = inner ? (first as GalerkinState) : (second as GalerkinState);
    this.galerkinState = localGalerkinState;
    this.table = inner ? (inTable ?? localGalerkinState.getElements()) : localGalerkinState.prepareElements();
    this.number = inner ? (second as number) : this.table.reserve(1);
    this.linkLists = inMode === GalerkinElement.UNCOMMITTED ? null : localGalerkinState.getLinkLists();
    if (inMode === GalerkinElement.COMMITTED) {
      this.linkLists!.prepare(this.number);
    }
    this.table.attach(this.number, this);
    this.radianceViews = [];
    this.receivedRadianceViews = [];
    this.unShotRadianceViews = null;
    this.edView = this.rdView = null as unknown as ColorRgbCell;
    this.makeViews();
    this.patch = null;
    this.geometry = null;

    if (inMode === GalerkinElement.ATTACHED) {
      this.attachFromColumns();
      return;
    }
    if (inMode === GalerkinElement.ATTACHED_SCENE_OBJECT) {
      super.setClassName(ElementTypes.ELEMENT_GALERKIN);
      return;
    }

    // As the C++ inner constructor
    this.setClassName(ElementTypes.ELEMENT_GALERKIN);
    this.setId(inMode === GalerkinElement.UNCOMMITTED ? 0 : GalerkinElement.numberOfElements + 1); // Let the IDs start from 1, not 0
    this.setPotential(0.0);
    this.setReceivedPotential(0.0);
    this.setUnShotPotential(0.0);
    this.setDirectPotential(0.0);
    this.patch = null;
    this.geometry = null;
    this.setParent(null);
    this.setRegularSubElements(null);
    this.setIrregularSubElements(null);
    this.setTransformToParent(null);
    this.setArea(0.0);
    this.setChildNumber(GalerkinElementRenderMode.NOT_A_REGULAR_SUB_ELEMENT);
    this.setBasisSize(0);
    this.setBasisUsed(0);
    this.setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
    this.setMinimumArea(Double.MAX_VALUE);
    this.setBlockerSize(0.0); // Correct eq. blocker size will be computed later on
    if (inMode === GalerkinElement.COMMITTED) {
      GalerkinElement.numberOfElements++;
    }

    if (inner) {
      return;
    }

    if (first instanceof Patch) {
      // Top-level element of the patch
      const inPatch = first;
      this.patch = inPatch;
      this.setArea(inPatch.getArea());
      this.setMinimumArea(this.getArea());
      this.setBlockerSize(2.0 * Math.sqrt(this.getArea() / Math.PI));
      this.setDirectPotential(0.0); // Every face starts without direct potential (DirectPotentialTable)

      this.setRd(PatchRadiometry.averageNormalAlbedo(inPatch, ScatteringComponent.REFLECTION_DIFFUSE));
      if (inPatch.material !== null && inPatch.material.hasEmission()) {
        this.setFlags(this.getFlags() | (ElementFlags.IS_LIGHT_SOURCE_MASK));
        this.setEd(PatchRadiometry.averageEmittance(inPatch, ScatteringComponent.DIFFUSE));
        this.getEd().scaleInverse(Math.PI, this.getEd()); // C++: setEd(getEd().scaleInverse(M_PI))
      }

      this.reAllocCoefficients();
      return;
    }

    // Cluster element of the geometry: the average projected area still needs to be determined
    this.geometry = first as RpkGeometry;
    this.setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
    this.setFlags(this.getFlags() | (ElementFlags.IS_CLUSTER_MASK));
    this.reAllocCoefficients();
    this.getRd().set(1.0, 1.0, 1.0); // C++: setRd(ColorRgb(1.0, 1.0, 1.0))
    // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
    GalerkinElement.numberOfClusters++;
  }

  /** Makes the views of the colour cells of the row, in the table of the handle */
  private makeViews(): void {
    const offset = this.table.getCoefficientOffset(this.number);
    const count = this.table.getCoefficientsPerElement();
    this.radianceViews = GalerkinElement.makeViewsOf(this.table.getRadianceCells(this.number), offset, count);
    this.receivedRadianceViews = GalerkinElement.makeViewsOf(this.table.getReceivedRadianceCells(this.number), offset, count);
    this.unShotRadianceViews = null;
    const colorOffset = this.table.getColorOffset(this.number);
    this.edView = new ColorRgbCell(this.table.getEdCells(this.number), colorOffset);
    this.rdView = new ColorRgbCell(this.table.getRdCells(this.number), colorOffset);
  }

  /**
  ATTACHED handle (see the constructor): a regular sub-element of the owner's
  table, read from the columns. Its id is its number + 1 (the id the owner
  gives every element of a solve, whose numbers are given in the order of the
  elements); the worker uses ids only to tell elements apart
  */
  private attachFromColumns(): void {
    super.setClassName(ElementTypes.ELEMENT_GALERKIN);
    super.setId(this.number + 1);
    const parent = this.table.getElement(this.table.getParent(this.number));
    const childNumber = this.getChildNumber();
    if (parent === null || childNumber < 0 || childNumber > 3) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "GalerkinElement::attachFromColumns", "Only regular sub-elements are attached on demand");
    }
    super.setParent(parent);
    this.patch = parent!.patch;
    this.setTransformToParent(this.patch!.numberOfVertices === 3
      ? GalerkinElement.triangleToParentTransformMatrix[childNumber]!
      : GalerkinElement.quadToParentTransformMatrix[childNumber]!);
  }

  /**
  TypeScript, parallel Jacobi worker, ATTACHED_SCENE_OBJECT handle: the id the
  owner gave the element and its scene object (the patch of a top-level
  element, or the geometry of a cluster)
  */
  public attachSceneObject(inId: number, inPatch: Patch | null, inGeometry: RpkGeometry | null): void {
    super.setId(inId);
    this.patch = inPatch;
    this.geometry = inGeometry;
  }

  /**
  TypeScript, parallel Jacobi worker: the parent reference from the parent
  column (the parent's handle must exist), nothing written
  */
  public attachParentFromColumn(): void {
    const parentNumber = this.table.getParent(this.number);
    super.setParent(parentNumber < 0 ? null : this.table.getElement(parentNumber));
  }

  /**
  The regular sub-elements. TypeScript, attached handle: made on demand from
  the first regular child column (see GalerkinElementTable.setHandleFactory)
  */
  public override getRegularSubElements(): Array<RpkElement | null> | null {
    const own = super.getRegularSubElements();
    if (own !== null || !this.table.isAttached()) {
      return own;
    }
    const first = this.table.getFirstRegularChild(this.number);
    if (first < 0) {
      return null;
    }
    const children: Array<RpkElement | null> = [
      this.table.getElement(first), this.table.getElement(first + 1),
      this.table.getElement(first + 2), this.table.getElement(first + 3),
    ];
    super.setRegularSubElements(children);
    this.table.noteMaterialized(this);
    return children;
  }

  /**
  TypeScript, parallel Jacobi: forgets the sub-element handles (uncommitted
  ones, or attached ones made on demand), leaving the columns as they are
  */
  public forgetRegularSubElements(): void {
    super.setRegularSubElements(null);
  }

  private static makeViewsOf(cells: Float64Array, offset: number, count: number): ColorRgbCell[] {
    const views: ColorRgbCell[] = new Array<ColorRgbCell>(count);
    for (let i = 0; i < count; i++) {
      views[i] = new ColorRgbCell(cells, offset + 3 * i);
    }
    return views;
  }

  /** Number (row) of the element in the GalerkinElementTable of its state */
  public getNumber(): number {
    return this.number;
  }

  /**
  What the C++ destructor does to the tables of the solve: gives back the rows
  of the links kept with the element, destroys the regular sub-elements and
  releases its row of the element table, and decrements the element
  counters. TypeScript adaptation: the objects themselves are left to the
  garbage collector
  */
  public destroy(): void {
    for (let i = 0; i < this.getNumberOfInteractions(); i++) {
      Interaction.release(this.getInteraction(i));
    }
    this.linkLists!.release(this.number);

    const regularSubElements = this.getRegularSubElements();
    if (regularSubElements !== null) {
      for (let i = 0; i < 4; i++) {
        const child = regularSubElements[i];
        if (child instanceof GalerkinElement) {
          child.destroy();
        }
      }
    }

    const cluster = this.isCluster();
    this.table.release(this.number);
    GalerkinElement.numberOfElements--;
    if (cluster) {
      GalerkinElement.numberOfClusters--;
    }
  }

  public static getNumberOfElements(): number {
    return GalerkinElement.numberOfElements;
  }

  public static getNumberOfClusters(): number {
    return GalerkinElement.numberOfClusters;
  }

  public static getNumberOfSurfaceElements(): number {
    return GalerkinElement.numberOfElements - GalerkinElement.numberOfClusters;
  }

  /**
  Top-level element of a face, read from the scene's RadianceElementTable
  bound to the state; null when the face has none or it is not a Galerkin
  element
  */
  public static fromPatch(galerkinState: GalerkinState, patch: Patch | null): GalerkinElement | null {
    const element = galerkinState.boundElement(patch);
    if (element === null || !(element instanceof GalerkinElement)) {
      return null;
    }
    return galerkinState.topLevelElement(patch!);
  }

  public static initializeBasis(): void {
    const quadrilateralRule = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
    const triangleRule = new TriangleCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
    GalerkinBasis.computeRegularFilterCoefficients(
      GalerkinBasis.mutableBasisForVertexCount(4),
      GalerkinElement.quadToParentTransformMatrix,
      quadrilateralRule,
    );
    GalerkinBasis.computeRegularFilterCoefficients(
      GalerkinBasis.mutableBasisForVertexCount(3),
      GalerkinElement.triangleToParentTransformMatrix,
      triangleRule,
    );
  }

  public regularSubDivide(epsilon: number): void {
    this.subdivide(this.table, GalerkinElement.COMMITTED, epsilon);
  }

  /**
  TypeScript, parallel Jacobi refinement phase: the same regular subdivision,
  with the children made UNCOMMITTED in the scratch table of the thread, and
  only the handle of this element pointing at them (no column of its table
  changes); the commit makes the committed ones in the serial order
  */
  public regularSubDivideUncommitted(scratch: GalerkinElementTable, epsilon: number): void {
    this.subdivide(scratch, GalerkinElement.UNCOMMITTED, epsilon);
  }

  private subdivide(childTable: GalerkinElementTable, mode: number, epsilon: number): void {
    if (this.isCluster()) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
    }

    if (this.getRegularSubElements() !== null) {
      return;
    }

    const children: Array<RpkElement | null> = new Array<RpkElement | null>(4).fill(null);
    // The four children have consecutive numbers
    const firstChildNumber = childTable.reserve(4);
    for (let i = 0; i < 4; i++) {
      const child = new GalerkinElement(this.galerkinState, firstChildNumber + i, childTable, mode);
      child.patch = this.patch;
      child.setParent(this);
      child.setTransformToParent((this.patch!.numberOfVertices === 3)
        ? GalerkinElement.triangleToParentTransformMatrix[i]!
        : GalerkinElement.quadToParentTransformMatrix[i]!);
      child.setArea(0.25 * this.getArea());
      child.setBlockerSize(2.0 * Math.sqrt(child.getArea() / Math.PI));
      child.setChildNumber(i);
      child.reAllocCoefficients();
      GalerkinBasis.push(this, this.getRadiance(), child, child.getRadiance(), epsilon);
      child.setPotential(this.getPotential());
      child.setDirectPotential(this.getDirectPotential());
      if (this.galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
        GalerkinBasis.push(this, this.getUnShotRadiance(), child, child.getUnShotRadiance(), epsilon);
        child.setUnShotPotential(this.getUnShotPotential());
      }
      child.setFlags(child.getFlags() | ((this.getFlags() & ElementFlags.IS_LIGHT_SOURCE_MASK)));
      child.setRd(this.getRd());
      child.setEd(this.getEd());
      children[i] = child;
    }
    if (mode === GalerkinElement.UNCOMMITTED) {
      super.setRegularSubElements(children);
    }
    else {
      this.setRegularSubElements(children);
    }
  }

  private regularSubElementAtPoint(u: number[], v: number[]): GalerkinElement {
    if (this.isCluster() || this.getRegularSubElements() === null || this.patch === null || u === null || v === null) {
      return this;
    }

    let childElement: RpkElement | null;
    const uu = u[0] ?? 0.0;
    const vv = v[0] ?? 0.0;
    switch (this.patch.numberOfVertices) {
      case 3:
        if (uu + vv <= 0.5) {
          childElement = this.getRegularSubElements()![0] ?? null;
          u[0] = uu * 2.0;
          v[0] = vv * 2.0;
        }
        else if (uu > 0.5) {
          childElement = this.getRegularSubElements()![1] ?? null;
          u[0] = (uu - 0.5) * 2.0;
          v[0] = vv * 2.0;
        }
        else if (vv > 0.5) {
          childElement = this.getRegularSubElements()![2] ?? null;
          u[0] = uu * 2.0;
          v[0] = (vv - 0.5) * 2.0;
        }
        else {
          childElement = this.getRegularSubElements()![3] ?? null;
          u[0] = (0.5 - uu) * 2.0;
          v[0] = (0.5 - vv) * 2.0;
        }
        break;
      case 4:
        if (vv <= 0.5) {
          if (uu < 0.5) {
            childElement = this.getRegularSubElements()![0] ?? null;
            u[0] = uu * 2.0;
          }
          else {
            childElement = this.getRegularSubElements()![1] ?? null;
            u[0] = (uu - 0.5) * 2.0;
          }
          v[0] = vv * 2.0;
        }
        else {
          if (uu < 0.5) {
            childElement = this.getRegularSubElements()![2] ?? null;
            u[0] = uu * 2.0;
          }
          else {
            childElement = this.getRegularSubElements()![3] ?? null;
            u[0] = (uu - 0.5) * 2.0;
          }
          v[0] = (vv - 0.5) * 2.0;
        }
        break;
      default:
        return this;
    }

    if (childElement instanceof GalerkinElement) {
      return childElement;
    }
    return this;
  }

  public regularLeafAtPoint(u: number[], v: number[]): GalerkinElement {
    let leaf: GalerkinElement = this;
    while (leaf.getRegularSubElements() !== null) {
      leaf = leaf.regularSubElementAtPoint(u, v);
    }
    return leaf;
  }

  public vertices(p: Vector3Dd[] | null): number {
    if (p === null) {
      return 0;
    }

    if (this.isCluster()) {
      const boundingBox = this.bounds(AxisAlignedBoundingBox.empty());
      boundingBox.corners(p);
      return 8;
    }

    if (this.patch === null) {
      return 0;
    }

    const topTrans = this.topTransform();
    let uv = new Vector2Dd();

    uv = new Vector2Dd(0.0, 0.0);
    if (topTrans !== null) {
      uv = topTrans.transformPoint(uv);
    }
    if (p[0] !== undefined) {
      p[0] = this.patch.uniformPoint(uv.x, uv.y)!;
    }

    uv = new Vector2Dd(1.0, 0.0);
    if (topTrans !== null) {
      uv = topTrans.transformPoint(uv);
    }
    if (p[1] !== undefined) {
      p[1] = this.patch.uniformPoint(uv.x, uv.y)!;
    }

    if (this.patch.numberOfVertices === 4) {
      uv = new Vector2Dd(1.0, 1.0);
      if (topTrans !== null) {
        uv = topTrans.transformPoint(uv);
      }
      if (p[2] !== undefined) {
        p[2] = this.patch.uniformPoint(uv.x, uv.y)!;
      }

      uv = new Vector2Dd(0.0, 1.0);
      if (topTrans !== null) {
        uv = topTrans.transformPoint(uv);
      }
      if (p[3] !== undefined) {
        p[3] = this.patch.uniformPoint(uv.x, uv.y)!;
      }
    }
    else {
      uv = new Vector2Dd(0.0, 1.0);
      if (topTrans !== null) {
        uv = topTrans.transformPoint(uv);
      }
      if (p[2] !== undefined) {
        p[2] = this.patch.uniformPoint(uv.x, uv.y)!;
      }
      if (p.length > 3 && p[3] !== undefined && p[3] !== null) {
        p[3] = new Vector3Dd(0.0, 0.0, 0.0);
      }
    }

    return this.patch.numberOfVertices;
  }

  /**
  Evaluates the radiance of a surface element at its vertices, in the order of
  vertices(), adding the ambient term when the state uses ambient radiance.
  Returns the number of vertices: 3 or 4
  */
  public vertexRadiances(radiances: ColorRgbMutable[]): number {
    const numberOfVertices = this.getPatch()!.numberOfVertices;

    if (numberOfVertices === 3) {
      radiances[0] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 0.0);
      radiances[1] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 1.0, 0.0);
      radiances[2] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 1.0);
    }
    else {
      radiances[0] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 0.0);
      radiances[1] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 1.0, 0.0);
      radiances[2] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 1.0, 1.0);
      radiances[3] = GalerkinBasis.radianceAtPoint(this, this.getRadiance(), 0.0, 1.0);
    }

    if (this.galerkinState.useAmbientRadiance !== 0) {
      const reflectivity = this.galerkinState.topLevelElement(this.getPatch()!).getRd();
      const ambient = new ColorRgbMutable();
      ambient.scalarProduct(reflectivity, this.galerkinState.ambientRadiance);
      for (let i = 0; i < numberOfVertices; i++) {
        radiances[i]!.add(radiances[i]!, ambient);
      }
    }

    return numberOfVertices;
  }

  /**
  Computes a bounding box for the element: the box of its geometry for a
  cluster, else the given box enlarged with the element vertices. C++
  updates the box through its pointer; the immutable box of the TypeScript
  port is passed in and returned
  */
  public bounds(boundingBox: AxisAlignedBoundingBox): AxisAlignedBoundingBox {
    if (this.isCluster() && this.geometry !== null) {
      return this.geometry.getBoundingBox();
    }

    const p: QuadPoints = [new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()];
    const numberOfVertices = this.vertices(p);
    for (let i = 0; i < numberOfVertices; i++) {
      const point = p[i];
      if (point !== undefined) {
        boundingBox = boundingBox.expandedBy(point);
      }
    }
    return boundingBox;
  }

  public midPoint(): Vector3Dd {
    if (this.isCluster()) {
      return this.geometry !== null ? this.geometry.getBoundingBox().centroid() : new Vector3Dd();
    }

    const p: OctPoints = [new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()];
    const numberOfVertices = this.vertices(p);
    let c = new Vector3Dd();
    for (let i = 0; i < numberOfVertices; i++) {
      const point = p[i];
      if (point !== undefined) {
        c = c.add(point);
      }
    }
    if (numberOfVertices > 0) {
      c = c.multiply(1.0 / numberOfVertices);
    }
    return c;
  }

  public initPolygon(polygon: ConvexPolygon | null): void {
    if (polygon === null) {
      return;
    }
    if (this.isCluster()) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "galerkinElementPolygon", "Cannot use this function for cluster elements");
      return;
    }
    if (this.patch === null) {
      return;
    }

    polygon.normal = new Vector3Dd(this.patch.getNormal().x(), this.patch.getNormal().y(), this.patch.getNormal().z());
    polygon.planeConstant = this.patch.getPlaneConstant();
    polygon.numberOfVertices = this.vertices(polygon.vertex);
    polygon.bounds = AxisAlignedBoundingBox.empty();
    for (let i = 0; i < polygon.numberOfVertices; i++) {
      const vertex = polygon.vertex[i];
      if (vertex !== undefined) {
        polygon.bounds = polygon.bounds.expandedBy(vertex);
      }
    }
  }

  public reAllocCoefficients(): void {
    let localBasisSize: number;

    if (this.isCluster()) {
      localBasisSize = 1;
    }
    else {
      switch (this.galerkinState.basisType) {
        case GalerkinBasisType.GALERKIN_CONSTANT:
          localBasisSize = 1;
          break;
        case GalerkinBasisType.GALERKIN_LINEAR:
          localBasisSize = 3;
          break;
        case GalerkinBasisType.GALERKIN_QUADRATIC:
          localBasisSize = 6;
          break;
        case GalerkinBasisType.GALERKIN_CUBIC:
          localBasisSize = 10;
          break;
        default:
          localBasisSize = 0;
          VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "galerkinElementReAllocCoefficients", "Invalid basis type " + this.galerkinState.basisType);
      }
    }

    if (localBasisSize > this.table.getCoefficientsPerElement()) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "reAllocCoefficients", "More radiance coefficients than the element table holds");
    }

    const keptBasisSize = Math.min(this.getBasisSize(), localBasisSize);

    GalerkinElement.clearCoefficients(this.radianceViews, keptBasisSize, localBasisSize);
    GalerkinElement.clearCoefficients(this.receivedRadianceViews, keptBasisSize, localBasisSize);

    if (this.galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
      if (this.isCluster()) {
        // A new cleared array, as the previous one was replaced by a cleared one
        this.table.setHasUnShotRadiance(this.number, false);
        this.table.setHasUnShotRadiance(this.number, true);
      }
      else if (this.getUnShotRadiance() !== null) {
        GalerkinElement.clearCoefficients(this.getUnShotRadiance()!, keptBasisSize, localBasisSize);
      }
      else {
        this.table.setHasUnShotRadiance(this.number, true);
        // While a top-level element is being constructed it is not in the
        // scene's element table yet, and it is its face's top-level element
        // (a patch without material has a black Ed)
        const topLevelElement = this.getParent() === null ? this : this.galerkinState.topLevelElement(this.patch!);
        const ed = topLevelElement.getEd();
        this.getUnShotRadiance()![0]!.set(ed.r, ed.g, ed.b); // C++: getUnShotRadiance()[0] = topLevelElement->getEd()
      }
    }
    else {
      this.table.setHasUnShotRadiance(this.number, false);
    }

    this.setBasisSize(localBasisSize);
    if (this.getBasisUsed() > this.getBasisSize()) {
      this.setBasisUsed(this.getBasisSize());
    }
  }

  /** C++ ColorRgbMath::arrayClear(coefficients + from, to - from) */
  private static clearCoefficients(coefficients: ColorRgbMutable[], from: number, to: number): void {
    for (let i = from; i < to; i++) {
      coefficients[i]!.clear();
    }
  }

  public getPatch(): Patch | null {
    return this.patch;
  }

  public setPatch(inPatch: Patch | null): void {
    this.patch = inPatch;
  }

  public getGeometry(): RpkGeometry | null {
    return this.geometry;
  }

  public setGeometry(value: RpkGeometry | null): void {
    this.geometry = value;
  }

  // Element data kept in the table
  /** The view of the Ed cells of the row (setEd copies into them) */
  public override getEd(): ColorRgbMutable {
    return this.edView;
  }

  public override setEd(value: ColorRgbMutable): void {
    this.table.setEd(this.number, value);
  }

  /** The view of the Rd cells of the row (setRd copies into them) */
  public override getRd(): ColorRgbMutable {
    return this.rdView;
  }

  public override setRd(value: ColorRgbMutable): void {
    this.table.setRd(this.number, value);
  }

  /** Radiance coefficients, in the table: coefficientsPerElement views, of which the basis size are in use */
  public override getRadiance(): ColorRgbMutable[] {
    return this.radianceViews;
  }

  public override getReceivedRadiance(): ColorRgbMutable[] {
    return this.receivedRadianceViews;
  }

  /** Un-shot radiance coefficients, or null when the row has none */
  public override getUnShotRadiance(): ColorRgbMutable[] | null {
    const cells = this.table.getUnShotRadianceCells(this.number);
    if (cells === null) {
      return null;
    }
    if (this.unShotRadianceViews === null || this.unShotRadianceViews[0]!.getCells() !== cells) {
      // The un-shot column of the chunk exists from the first row that asked for it on
      this.unShotRadianceViews = GalerkinElement.makeViewsOf(cells, this.table.getCoefficientOffset(this.number), this.table.getCoefficientsPerElement());
    }
    return this.unShotRadianceViews;
  }

  /** Whether the row has un-shot radiance (see GalerkinElementTable.setHasUnShotRadiance) */
  public hasUnShotRadiance(): boolean {
    return this.table.hasUnShotRadiance(this.number);
  }

  /** The coefficients live in the table: these setters are an error */
  public override setRadiance(_value: ColorRgbMutable[] | null): void {
    VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "setRadiance", "The radiance coefficients live in the element table");
  }

  public override setReceivedRadiance(_value: ColorRgbMutable[] | null): void {
    VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "setReceivedRadiance", "The radiance coefficients live in the element table");
  }

  public override setUnShotRadiance(_value: ColorRgbMutable[] | null): void {
    VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "setUnShotRadiance", "The radiance coefficients live in the element table");
  }

  public override getArea(): number {
    return this.table.getArea(this.number);
  }

  public override setArea(value: number): void {
    this.table.setArea(this.number, value);
  }

  public override getFlags(): number {
    return this.table.getFlags(this.number);
  }

  public override setFlags(value: number): void {
    this.table.setFlags(this.number, value);
  }

  /** Sets the parent reference and the parent number column */
  public override setParent(value: RpkElement | null): void {
    super.setParent(value);
    this.table.setParent(this.number, value === null ? -1 : (value as GalerkinElement).getNumber());
  }

  /** Sets the children references and the first regular child number column */
  public override setRegularSubElements(value: Array<RpkElement | null> | null): void {
    super.setRegularSubElements(value);
    this.table.setFirstRegularChild(this.number, value === null ? -1 : (value[0] as GalerkinElement).getNumber());
  }

  /** Number of the parent, or -1 */
  public getParentNumber(): number {
    return this.table.getParent(this.number);
  }

  /** Number of the first of the four (consecutive) regular children, or -1 */
  public getFirstRegularChildNumber(): number {
    return this.table.getFirstRegularChild(this.number);
  }

  // Galerkin data kept in the table
  public getPotential(): number {
    return this.table.getPotential(this.number);
  }

  public setPotential(value: number): void {
    this.table.setPotential(this.number, value);
  }

  public getReceivedPotential(): number {
    return this.table.getReceivedPotential(this.number);
  }

  public setReceivedPotential(value: number): void {
    this.table.setReceivedPotential(this.number, value);
  }

  public getUnShotPotential(): number {
    return this.table.getUnShotPotential(this.number);
  }

  public setUnShotPotential(value: number): void {
    this.table.setUnShotPotential(this.number, value);
  }

  public getDirectPotential(): number {
    return this.table.getDirectPotential(this.number);
  }

  public setDirectPotential(value: number): void {
    this.table.setDirectPotential(this.number, value);
  }

  public getMinimumArea(): number {
    return this.table.getMinimumArea(this.number);
  }

  public setMinimumArea(value: number): void {
    this.table.setMinimumArea(this.number, value);
  }

  public getBlockerSize(): number {
    return this.table.getBlockerSize(this.number);
  }

  public setBlockerSize(value: number): void {
    this.table.setBlockerSize(this.number, value);
  }

  public getNumberOfPatches(): number {
    return this.table.getNumberOfPatches(this.number);
  }

  public setNumberOfPatches(value: number): void {
    this.table.setNumberOfPatches(this.number, value);
  }

  public getChildNumber(): number {
    return this.table.getChildNumber(this.number);
  }

  public setChildNumber(value: number): void {
    this.table.setChildNumber(this.number, value);
  }

  public getBasisSize(): number {
    return this.table.getBasisSize(this.number);
  }

  public setBasisSize(value: number): void {
    this.table.setBasisSize(this.number, value);
  }

  public getBasisUsed(): number {
    return this.table.getBasisUsed(this.number);
  }

  public setBasisUsed(value: number): void {
    this.table.setBasisUsed(this.number, value);
  }

  // The links of the element, kept as rows of the link table of the state
  // The links of the element: its list in the GalerkinLinkListTable of the
  // state (link rows of its GalerkinLinkTable)
  public getNumberOfInteractions(): number {
    return this.linkLists!.getSize(this.number);
  }

  public getInteraction(index: number): Interaction {
    return this.galerkinState.getLinks().getLink(this.linkLists!.get(this.number, index));
  }

  /** Appends the link to the list */
  public addInteraction(link: Interaction): void {
    this.linkLists!.add(this.number, link.getRow());
  }

  /** Replaces the link at the index */
  public setInteraction(index: number, link: Interaction): void {
    this.linkLists!.set(this.number, index, link.getRow());
  }

  /** Removes the links from the index on (only shrinks) */
  public truncateInteractions(size: number): void {
    this.linkLists!.truncate(this.number, size);
  }

  public getGalerkinState(): GalerkinState {
    return this.galerkinState;
  }
}
