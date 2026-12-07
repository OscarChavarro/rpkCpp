/**
Monte Carlo radiosity element type
*/

import { String as JavaString } from "vitral/dist/java/lang/String";
import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { PatchVisitor } from "../../environment/geometry/elements/PatchVisitor";
import { Niederreiter63 } from "vitral/dist/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter63";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { Element } from "../../environment/geometry/elements/Element";
import { ElementFlags } from "../../environment/geometry/elements/ElementFlags";
import { ElementTypes } from "../../environment/geometry/elements/ElementTypes";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { RpkVertex } from "../../environment/geometry/elements/RpkVertex";
import { ToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { Basismcrad } from "./Basismcrad";
import { Coefficientsmcrad } from "./Coefficientsmcrad";
import { ElementHierarchyState } from "./ElementHierarchyState";
import { StochasticRadiosityBasis } from "./StochasticRadiosityBasis";
import { McradP } from "./McradP";
import { StochasticRadiosityBasisState } from "./StochasticRadiosityBasisState";
import { StochasticRelaxation } from "./StochasticRelaxation";
import { WhatToShow } from "./WhatToShow";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "vitral/dist/vsdk/toolkit/environment/material/ScatteringComponent";

export class StochasticRadiosityElement extends Element {
  public patch: Patch | null;
  public geometry: RpkGeometry | null;
  public rayIndex: Niederreiter63.Index; // Incremented each time a ray is shot from the element
  public quality: number;
  public samplingProbability: number;
  public ng: number;

  public basis: StochasticRadiosityBasis | null;
  public sourceRad: ColorRgbMutable;

  public importance: number;
  public unShotImportance: number;
  public receivedImportance: number;
  public sourceImportance: number;
  public importanceRayIndex: Niederreiter63.Index; // Ray index for importance propagation

  public midPoint: Vector3Dd;
  public vertices: Array<RpkVertex | null>;
  public childNumber: number;
  public numberOfVertices: number;

  private static coefficientPoolsInitialized = 0;
  private static nextId = 1;

  public constructor() {
    super();
    this.patch = null;
    this.geometry = null;
    this.rayIndex = 0n;
    this.quality = 0.0;
    this.samplingProbability = 0.0;
    this.ng = 0.0;
    this.basis = null;
    this.sourceRad = new ColorRgbMutable();
    this.importance = 0.0;
    this.unShotImportance = 0.0;
    this.receivedImportance = 0.0;
    this.sourceImportance = 0.0;
    this.importanceRayIndex = 0n;
    this.midPoint = new Vector3Dd();
    this.vertices = [null, null, null, null];
    this.childNumber = -1;
    this.numberOfVertices = 0;
    this.setClassName(ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY);
  }

  public destroy(): void {
  }

  public static coefficientPoolsAreInitialized(): boolean {
    return StochasticRadiosityElement.coefficientPoolsInitialized !== 0;
  }

  public static markCoefficientPoolsInitialized(): void {
    StochasticRadiosityElement.coefficientPoolsInitialized = 1;
  }

  private static vertexAttachElement(v: RpkVertex, elem: StochasticRadiosityElement): void {
    elem.setClassName(ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY);
    if (v.radianceData === null) {
      v.radianceData = [];
    }
    v.radianceData.push(elem);
  }

  private static createElement(): StochasticRadiosityElement {
    const elem = new StochasticRadiosityElement();

    elem.patch = null;
    elem.geometry = null;
    elem.setId(StochasticRadiosityElement.nextId);
    StochasticRadiosityElement.nextId++;
    elem.setArea(0.0);
    Coefficientsmcrad.initCoefficients(elem);

    elem.getEd().clear();
    elem.getRd().clear();

    elem.rayIndex = 0n;
    elem.quality = 0;
    elem.ng = 0.0;

    elem.importance = 0.0;
    elem.unShotImportance = 0.0;
    elem.sourceImportance = 0.0;
    elem.importanceRayIndex = 0n;

    elem.midPoint = new Vector3Dd(0.0, 0.0, 0.0);
    elem.vertices[0] = null;
    elem.vertices[1] = null;
    elem.vertices[2] = null;
    elem.vertices[3] = null;
    elem.setParent(null);
    elem.setRegularSubElements(null);
    elem.setIrregularSubElements(null);
    elem.setTransformToParent(null);
    elem.childNumber = -1;
    elem.numberOfVertices = 0;
    elem.setFlags(0x00);

    ElementHierarchyState.activeState().nr_elements++;

    return elem;
  }

  public static stochasticRadiosityElementCreateFromPatch(patch: Patch): StochasticRadiosityElement {
    const elem = StochasticRadiosityElement.createElement();
    elem.patch = patch;
    elem.setFlags(0x00);
    elem.setArea(patch.getArea());
    elem.midPoint = patch.midPoint();
    elem.numberOfVertices = patch.numberOfVertices;
    for (let i = 0; i < elem.numberOfVertices; i++) {
      elem.vertices[i] = patch.vertex[i]!;
      StochasticRadiosityElement.vertexAttachElement(elem.vertices[i]!, elem);
    }

    Coefficientsmcrad.allocCoefficients(elem);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getUnShotRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getReceivedRadiance(), elem.basis);

    elem.setEd(PatchVisitor.averageEmittance(patch, ScatteringComponent.DIFFUSE));
    elem.getEd().scaleInverse(globalThis.Math.PI, elem.getEd());
    elem.setRd(PatchVisitor.averageNormalAlbedo(patch, ScatteringComponent.REFLECTION_DIFFUSE));

    return elem;
  }

  private static monteCarloRadiosityCreateCluster(geometry: RpkGeometry): StochasticRadiosityElement {
    const elem = StochasticRadiosityElement.createElement();

    elem.geometry = geometry;
    elem.setFlags(ElementFlags.IS_CLUSTER_MASK);

    elem.getRd().setMonochrome(1.0);
    elem.getEd().clear();

    elem.midPoint = geometry.boundingBox.centroid();

    Coefficientsmcrad.allocCoefficients(elem);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getUnShotRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getReceivedRadiance(), elem.basis);
    elem.importance = 0.0;
    elem.unShotImportance = 0.0;
    elem.receivedImportance = 0.0;

    ElementHierarchyState.activeState().nr_clusters++;

    return elem;
  }

  private static monteCarloRadiosityCreateSurfaceElementChild(patch: Patch, parent: StochasticRadiosityElement): void {
    const elem = McradP.topLevelStochasticRadiosityElement(patch) as StochasticRadiosityElement; // Created before
    elem.setParent(parent);

    elem.setClassName(ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY);
    if (parent.getIrregularSubElements() === null) {
      parent.setIrregularSubElements([]);
    }
    parent.getIrregularSubElements()!.push(elem);
  }

  private static monteCarloRadiosityCreateClusterChild(geometry: RpkGeometry, parent: StochasticRadiosityElement): void {
    const subCluster = StochasticRadiosityElement.monteCarloRadiosityCreateClusterHierarchyRecursive(geometry);
    subCluster.setParent(parent);
    subCluster.setClassName(ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY);
    if (parent.getIrregularSubElements() === null) {
      parent.setIrregularSubElements([]);
    }
    parent.getIrregularSubElements()!.push(subCluster);
  }

  private static monteCarloRadiosityInitClusterPull(parent: StochasticRadiosityElement, child: StochasticRadiosityElement): void {
    parent.setArea(parent.getArea() + (child.getArea()));
    StochasticRadiosityElement.stochasticRadiosityElementPullRadiance(parent, child, parent.getRadiance()!, child.getRadiance()!);
    StochasticRadiosityElement.stochasticRadiosityElementPullRadiance(parent, child, parent.getUnShotRadiance()!, child.getUnShotRadiance()!);
    StochasticRadiosityElement.stochasticRadiosityElementPullRadiance(parent, child, parent.getReceivedRadiance()!, child.getReceivedRadiance()!);
    parent.importance += child.getArea() / parent.getArea() * child.importance;
    parent.unShotImportance += child.getArea() / parent.getArea() * child.unShotImportance;
    parent.receivedImportance += child.getArea() / parent.getArea() * child.receivedImportance;

    parent.getEd().addScaled(parent.getEd(), child.getArea(), child.getEd());
  }

  private static monteCarloRadiosityCreateClusterChildren(parent: StochasticRadiosityElement): void {
    const geometry = parent.geometry!;

    if (geometry.isCompound()) {
      const geometryList = RpkGeometry.primitiveListCopy(geometry);
      for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
          StochasticRadiosityElement.monteCarloRadiosityCreateClusterChild(geometryList[i]!, parent);
      }
    }
    else {
      const patchList = RpkGeometry.patchListReference(geometry);
      for (let i = 0; patchList !== null && i < patchList.length; i++) {
        StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceElementChild(patchList[i]!, parent);
      }
    }

    for (let i = 0; parent.getIrregularSubElements() !== null && i < parent.getIrregularSubElements()!.length; i++) {
      StochasticRadiosityElement.monteCarloRadiosityInitClusterPull(parent, parent.getIrregularSubElements()![i] as StochasticRadiosityElement);
    }
    parent.getEd().scaleInverse(parent.getArea(), parent.getEd());
  }

  private static monteCarloRadiosityCreateClusterHierarchyRecursive(world: RpkGeometry): StochasticRadiosityElement {
    const topCluster = StochasticRadiosityElement.monteCarloRadiosityCreateCluster(world);
    world.radianceData = topCluster;
    StochasticRadiosityElement.monteCarloRadiosityCreateClusterChildren(topCluster);
    return topCluster;
  }

  public static stochasticRadiosityElementCreateFromGeometry(world: RpkGeometry | null): StochasticRadiosityElement | null {
    if (world === null) {
      return null;
    }
    return StochasticRadiosityElement.monteCarloRadiosityCreateClusterHierarchyRecursive(world);
  }

  /**
Determine the (u, v) coordinate range of the element w.r.t. the patch to
which it belongs when using regular quadtree subdivision in
order to efficiently generate samples with Niederreiter63::getNextPointInRange(),
which creates a sample on a quadrilateral
subdomain, called a "dyadic box" in QMC literature. All samples in
such a dyadic box have the same most significant bits. This routine
basically computes what these most significant bits are. The computation
is based on the regular quadtree subdivision of a quadrilateral, as
shown above. If a triangular element is to be sampled, the quadrilateral
sample needs to be "folded" into the triangle: Niederreiter63::foldSample()
does this
*/
  public static stochasticRadiosityElementRange(
    elem: StochasticRadiosityElement,
    numberOfBits: number[],
    mostSignificantBits1: Niederreiter63.Index[],
    rMostSignificantBits2: Niederreiter63.Index[]
  ): void {
    const niederreiter = new Niederreiter63();
    let nb = 0;
    let b1 = 0n;
    let b2 = 0n;
    let current = elem;
    while (current.childNumber >= 0) {
      nb++;
      b1 = (b1 << 1n) | BigInt(current.childNumber & 1);
      b2 = (b2 >> 1n) | (BigInt(current.childNumber & 2) << BigInt(niederreiter.getNumberOfBits() - 2));
      current = current.getParent() as StochasticRadiosityElement;
    }

    numberOfBits[0] = nb;
    mostSignificantBits1[0] = b1;
    rMostSignificantBits2[0] = b2;
  }

  /**
Determines the regular sub-element at point (u,v) of the given parent
element. Returns the parent element itself if there are no regular sub-elements.
The point is transformed to the corresponding point on the sub-element
*/
  public static stochasticRadiosityElementRegularSubElementAtPoint(
    parent: StochasticRadiosityElement,
    u: number[],
    v: number[]
  ): StochasticRadiosityElement | null {
    let child: StochasticRadiosityElement | null = null;
    const _u = u[0]!;
    const _v = v[0]!;

    if (parent.isCluster() || parent.getRegularSubElements() === null) {
      return null;
    }

    switch (parent.numberOfVertices) {
      case 3:
        if (_u + _v <= 0.5) {
          child = parent.getRegularSubElements()![0] as StochasticRadiosityElement;
          u[0] = _u * 2.0;
          v[0] = _v * 2.0;
        }
        else if (_u > 0.5) {
          child = parent.getRegularSubElements()![1] as StochasticRadiosityElement;
          u[0] = (_u - 0.5) * 2.0;
          v[0] = _v * 2.0;
        }
        else if (_v > 0.5) {
          child = parent.getRegularSubElements()![2] as StochasticRadiosityElement;
          u[0] = _u * 2.0;
          v[0] = (_v - 0.5) * 2.0;
        }
        else {
          child = parent.getRegularSubElements()![3] as StochasticRadiosityElement;
          u[0] = (0.5 - _u) * 2.0;
          v[0] = (0.5 - _v) * 2.0;
        }
        break;
      case 4:
        if (_v <= 0.5) {
          if (_u < 0.5) {
            child = parent.getRegularSubElements()![0] as StochasticRadiosityElement;
            u[0] = _u * 2.0;
          }
          else {
            child = parent.getRegularSubElements()![1] as StochasticRadiosityElement;
            u[0] = (_u - 0.5) * 2.0;
          }
          v[0] = _v * 2.0;
        }
        else {
          if (_u < 0.5) {
            child = parent.getRegularSubElements()![2] as StochasticRadiosityElement;
            u[0] = _u * 2.0;
          }
          else {
            child = parent.getRegularSubElements()![3] as StochasticRadiosityElement;
            u[0] = (_u - 0.5) * 2.0;
          }
          v[0] = (_v - 0.5) * 2.0;
        }
        break;
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "galerkinElementRegularSubElementAtPoint", "Can handle only triangular or quadrilateral elements");
        break;
    }

    return child;
  }

  /**
Returns the leaf regular sub-element of 'top' at the point (u,v) (uniform
coordinates!). (u,v) is transformed to the coordinates of the corresponding
point on the leaf element. 'top' is a surface element, not a cluster
*/
  public static stochasticRadiosityElementRegularLeafElementAtPoint(top: StochasticRadiosityElement, u: number[], v: number[]): StochasticRadiosityElement {
    let leaf: StochasticRadiosityElement = top;

    while (leaf.getRegularSubElements() !== null) {
      leaf = StochasticRadiosityElement.stochasticRadiosityElementRegularSubElementAtPoint(leaf, u, v)!;
    }

    return leaf;
  }

  private static monteCarloRadiosityInstallCoordinate(coord: Vector3Dd): Vector3Dd {
    const v = new Vector3Dd(coord.x(), coord.y(), coord.z());
    ElementHierarchyState.activeState().coords!.add(v);
    return v;
  }

  private static monteCarloRadiosityInstallNormal(normal: Vector3Dd): Vector3Dd {
    const v = new Vector3Dd(normal.x(), normal.y(), normal.z());
    ElementHierarchyState.activeState().normals!.add(v);
    return v;
  }

  private static monteCarloRadiosityInstallTexCoord(texCoord: Vector3Dd): Vector3Dd {
    const t = new Vector3Dd(texCoord.x(), texCoord.y(), texCoord.z());
    ElementHierarchyState.activeState().texCoords!.add(t);
    return t;
  }

  private static monteCarloRadiosityInstallVertex(coord: Vector3Dd, normal: Vector3Dd, texCoord: Vector3Dd | null): RpkVertex {
    const newPatchList: Patch[] = [];
    const v = new RpkVertex(coord, normal, texCoord, newPatchList);
    ElementHierarchyState.activeState().vertices!.add(v);
    return v;
  }

  private static monteCarloRadiosityNewMidpointVertex(elem: StochasticRadiosityElement, v1: RpkVertex, v2: RpkVertex): RpkVertex {
    let coord = new Vector3Dd();
    let norm = new Vector3Dd();
    let texCoord = new Vector3Dd();
    let p: Vector3Dd;
    let n: Vector3Dd;
    let t: Vector3Dd | null;

    coord = v1.point.add(v2.point).multiply(0.5);
    p = StochasticRadiosityElement.monteCarloRadiosityInstallCoordinate(coord);

    if (v1.normal !== null && v2.normal !== null) {
      norm = v1.normal.add(v2.normal).multiply(0.5);
      n = StochasticRadiosityElement.monteCarloRadiosityInstallNormal(norm);
    }
    else {
      n = elem.patch!.getNormal();
    }

    if (v1.textureCoordinates !== null && v2.textureCoordinates !== null) {
      texCoord = v1.textureCoordinates.add(v2.textureCoordinates).multiply(0.5);
      t = StochasticRadiosityElement.monteCarloRadiosityInstallTexCoord(texCoord);
    }
    else {
      t = null;
    }

    return StochasticRadiosityElement.monteCarloRadiosityInstallVertex(p, n, t);
  }

  /**
Finds the surface element adjacent to 'elem' across the edge with index
'edgeNumber'. That edge is defined by:
  elem->vertices[edgeNumber]
  elem->vertices[(edgeNumber + 1) % elem->numberOfVertices]
The method searches the stochastic radiosity elements attached to the second
vertex and returns the first element (different from 'elem') that contains the
same edge with opposite orientation. Returns nullptr when no neighbour is
found.
*/
  private static monteCarloRadiosityElementNeighbour(elem: StochasticRadiosityElement, edgeNumber: number): StochasticRadiosityElement | null {
    const from = elem.vertices[edgeNumber]!;
    const to = elem.vertices[(edgeNumber + 1) % elem.numberOfVertices]!;

    for (let i = 0; to.radianceData !== null && i < to.radianceData.length; i++) {
      const element = to.radianceData[i]!;
      if (element.getClassName() !== ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY) {
        continue;
      }
      const e = element as StochasticRadiosityElement;
      if (
        e !== elem && (
          (
            e.numberOfVertices === 3
            && (
              (e.vertices[0] === to && e.vertices[1] === from)
              || (e.vertices[1] === to && e.vertices[2] === from)
              || (e.vertices[2] === to && e.vertices[0] === from)
            )
          )
          || (
            e.numberOfVertices === 4
            && (
              (e.vertices[0] === to && e.vertices[1] === from)
              || (e.vertices[1] === to && e.vertices[2] === from)
              || (e.vertices[2] === to && e.vertices[3] === from)
              || (e.vertices[3] === to && e.vertices[0] === from)
            )
          )
        )
      ) {
        return e;
      }
    }

    return null;
  }

  public static stochasticRadiosityElementEdgeMidpointVertex(elem: StochasticRadiosityElement, edgeNumber: number): RpkVertex | null {
    let v: RpkVertex | null = null;
    const to = elem.vertices[(edgeNumber + 1) % elem.numberOfVertices]!;
    const neighbour = StochasticRadiosityElement.monteCarloRadiosityElementNeighbour(elem, edgeNumber);

    if (neighbour !== null && neighbour.getRegularSubElements() !== null) {
      let index: number;

      if (to === neighbour.vertices[0]) {
        index = 0;
      }
      else if (to === neighbour.vertices[1]) {
        index = 1;
      }
      else if (to === neighbour.vertices[2]) {
        index = 2;
      }
      else if (to === neighbour.vertices[3]) {
        index = 3;
      }
      else {
        index = -1;
      }

      switch (neighbour.numberOfVertices) {
        case 3:
          switch (index) {
            case 0:
              v = (neighbour.getRegularSubElements()![0] as StochasticRadiosityElement).vertices[1]!;
              break;
            case 1:
              v = (neighbour.getRegularSubElements()![1] as StochasticRadiosityElement).vertices[2]!;
              break;
            case 2:
              v = (neighbour.getRegularSubElements()![2] as StochasticRadiosityElement).vertices[0]!;
              break;
            default:
              VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "EdgeMidpointVertex", JavaString.format("Invalid vertex index %d", index).toString());
              break;
          }
          break;
        case 4:
          switch (index) {
            case 0:
              v = (neighbour.getRegularSubElements()![0] as StochasticRadiosityElement).vertices[1]!;
              break;
            case 1:
              v = (neighbour.getRegularSubElements()![1] as StochasticRadiosityElement).vertices[2]!;
              break;
            case 2:
              v = (neighbour.getRegularSubElements()![3] as StochasticRadiosityElement).vertices[3]!;
              break;
            case 3:
              v = (neighbour.getRegularSubElements()![2] as StochasticRadiosityElement).vertices[0]!;
              break;
            default:
              VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "EdgeMidpointVertex", JavaString.format("Invalid vertex index %d", index).toString());
              break;
          }
          break;
        default:
          VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "EdgeMidpointVertex", "only triangular and quadrilateral elements are supported");
          break;
      }
    }

    return v;
  }

  private static monteCarloRadiosityNewEdgeMidpointVertex(elem: StochasticRadiosityElement, edgeNumber: number): RpkVertex {
    let v = StochasticRadiosityElement.stochasticRadiosityElementEdgeMidpointVertex(elem, edgeNumber);
    if (v === null) {
      const from = elem.vertices[edgeNumber]!;
      const to = elem.vertices[(edgeNumber + 1) % elem.numberOfVertices]!;
      v = StochasticRadiosityElement.monteCarloRadiosityNewMidpointVertex(elem, from, to);
    }
    return v;
  }

  private static galerkinElementMidpoint(elem: StochasticRadiosityElement, epsilon: number): Vector3Dd {
    elem.midPoint = new Vector3Dd(0.0, 0.0, 0.0);
    for (let i = 0; i < elem.numberOfVertices; i++) {
      elem.midPoint = elem.midPoint.add(elem.vertices[i]!.point);
    }
    elem.midPoint = elem.midPoint.multiplyByInverse(elem.numberOfVertices, epsilon);

    return elem.midPoint;
  }

  /**
Only for surface elements
*/
  public static stochasticRadiosityElementIsTextured(elem: StochasticRadiosityElement): boolean {
    if (elem.isCluster()) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "stochasticRadiosityElementIsTextured", "this routine should not be called for cluster elements");
      return false;
    }
    const mat = elem.patch!.material;
    return mat !== null && mat.getBsdf() !== null && mat.getBsdf()!.splitBsdfIsTextured();
  }

  /**
Uses elem->Rd for surface elements
*/
  public static stochasticRadiosityElementScalarReflectance(elem: StochasticRadiosityElement, epsilon: number): number {
    let rd: number;

    if (elem.isCluster()) {
      return 1.0;
    }

    rd = elem.getRd().maximumComponent();
    if (rd < epsilon) {
      rd = epsilon;
    }
    return rd;
  }

  /**
Computes average reflectance and emittance of a surface sub-element
*/
  private static monteCarloRadiosityElementComputeAverageReflectanceAndEmittance(elem: StochasticRadiosityElement, epsilon: number): void {
    const patch = elem.patch!;
    const nbits = [0];
    const msb1: Niederreiter63.Index[] = [0n];
    const rMostSignificantBit2: Niederreiter63.Index[] = [0n];
    const n: Niederreiter63.Index[] = [1n];
    const albedo = new ColorRgbMutable();
    const emittance = new ColorRgbMutable();
    const hit = new RpkRayHit();
    hit.init(patch, patch.midPoint(), patch.getNormal(), patch.material);

    const isTextured = StochasticRadiosityElement.stochasticRadiosityElementIsTextured(elem);
    const numberOfSamples = isTextured ? 100 : 1;
    albedo.clear();
    emittance.clear();
    StochasticRadiosityElement.stochasticRadiosityElementRange(elem, nbits, msb1, rMostSignificantBit2);

    const niederreiter = new Niederreiter63();
    const xi: Niederreiter63.Point = [0n, 0n, 0n, 0n];
    n[0] = 1n;
    for (let i = 0; i < numberOfSamples; i++, n[0] = n[0]! + 1n) {
      let sample: ColorRgbMutable;
      if (!niederreiter.getNextPointInRange(n, +1, nbits[0]!, msb1[0]!, rMostSignificantBit2[0]!, xi)) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "monteCarloRadiosityElementComputeAverageReflectanceAndEmittance",
          "Overflow in Niederreiter sequence: a 63-bit sequence is not enough");
        return;
      }
      hit.setUv(niederreiter.toUnitInterval(xi[0]), niederreiter.toUnitInterval(xi[1]));
      const position = patch.uniformPoint(hit.getUv().x, hit.getUv().y) ?? hit.getPoint();
      hit.setPoint(position);
      if (patch.material !== null && patch.material.getBsdf() !== null) {
        const shadingPointOk = [false];
        const shadingPoint = hit.shadingPoint(shadingPointOk, epsilon);
        if (shadingPointOk[0]) {
          sample = patch.material.getBsdf()!.splitBsdfScatteredPower(shadingPoint, ScatteringComponent.REFLECTION_DIFFUSE);
          albedo.add(albedo, sample);
        }
      }
      if (patch.material !== null && patch.material.getEdf() !== null) {
        const shadingPointOk = [false];
        const shadingPoint = hit.shadingPoint(shadingPointOk, epsilon);
        if (shadingPointOk[0]) {
          sample = patch.material.getEdf()!.phongEmittance(shadingPoint, ScatteringComponent.DIFFUSE);
          emittance.add(emittance, sample);
        }
      }
    }
    elem.getRd().scaleInverse(numberOfSamples, albedo);
    elem.getEd().scaleInverse(numberOfSamples, emittance);
  }

  /**
Initial push operation for surface sub-elements
*/
  private static monteCarloRadiosityInitSurfacePush(parent: StochasticRadiosityElement, child: StochasticRadiosityElement, epsilon: number): void {
    child.sourceRad = new ColorRgbMutable(parent.sourceRad.r, parent.sourceRad.g, parent.sourceRad.b);
    StochasticRadiosityElement.stochasticRadiosityElementPushRadiance(parent, child, parent.getRadiance()!, child.getRadiance()!);
    StochasticRadiosityElement.stochasticRadiosityElementPushRadiance(parent, child, parent.getUnShotRadiance()!, child.getUnShotRadiance()!);

    const parentImportance = [parent.importance];
    const childImportance = [child.importance];
    StochasticRadiosityElement.stochasticRadiosityElementPushImportance(parentImportance, childImportance);
    child.importance = childImportance[0]!;

    const parentSourceImportance = [parent.sourceImportance];
    const childSourceImportance = [child.sourceImportance];
    StochasticRadiosityElement.stochasticRadiosityElementPushImportance(parentSourceImportance, childSourceImportance);
    child.sourceImportance = childSourceImportance[0]!;

    const parentUnShotImportance = [parent.unShotImportance];
    const childUnShotImportance = [child.unShotImportance];
    StochasticRadiosityElement.stochasticRadiosityElementPushImportance(parentUnShotImportance, childUnShotImportance);
    child.unShotImportance = childUnShotImportance[0]!;

    child.rayIndex = parent.rayIndex;
    child.quality = parent.quality;
    child.samplingProbability = parent.samplingProbability * child.getArea() / parent.getArea();

    child.setRd(new ColorRgbMutable(parent.getRd().r, parent.getRd().g, parent.getRd().b));
    child.setEd(new ColorRgbMutable(parent.getEd().r, parent.getEd().g, parent.getEd().b));
    StochasticRadiosityElement.monteCarloRadiosityElementComputeAverageReflectanceAndEmittance(child, epsilon);
  }

  /**
Creates a sub-element of the element "*parent", stores it as the
sub-element number "childNumber". Tha value of "v3" is unused in the
process of triangle subdivision.
*/
  private static monteCarloRadiosityCreateSurfaceSubElement(
    parent: StochasticRadiosityElement,
    childNumber: number,
    v0: RpkVertex,
    v1: RpkVertex,
    v2: RpkVertex,
    v3: RpkVertex | null,
    epsilon: number
  ): StochasticRadiosityElement {
    const basisState = StochasticRadiosityBasisState.activeState();
    const elem = StochasticRadiosityElement.createElement();
    parent.getRegularSubElements()![childNumber] = elem;

    elem.patch = parent.patch;
    elem.numberOfVertices = parent.numberOfVertices;
    elem.vertices[0] = v0;
    elem.vertices[1] = v1;
    elem.vertices[2] = v2;
    elem.vertices[3] = v3;
    for (let i = 0; i < elem.numberOfVertices; i++) {
      StochasticRadiosityElement.vertexAttachElement(elem.vertices[i]!, elem);
    }

    elem.setArea(0.25 * parent.getArea());
    elem.midPoint = StochasticRadiosityElement.galerkinElementMidpoint(elem, epsilon);

    elem.setParent(parent);
    elem.childNumber = childNumber;
    elem.setTransformToParent(elem.numberOfVertices === 3
      ? basisState.triangleUpTransform[childNumber]!
      : basisState.quadUpTransform[childNumber]!);

    Coefficientsmcrad.allocCoefficients(elem);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getUnShotRadiance(), elem.basis);
    Coefficientsmcrad.stochasticRadiosityClearCoefficients(elem.getReceivedRadiance(), elem.basis);
    elem.importance = 0.0;
    elem.unShotImportance = 0.0;
    elem.receivedImportance = 0.0;
    StochasticRadiosityElement.monteCarloRadiosityInitSurfacePush(parent, elem, epsilon);

    return elem;
  }

  /**
Create sub-elements: regular subdivision, see drawings above
*/
  private static monteCarloRadiosityRegularSubdivideTriangle(element: StochasticRadiosityElement, epsilon: number): StochasticRadiosityElement[] {
    const v0 = element.vertices[0]!;
    const v1 = element.vertices[1]!;
    const v2 = element.vertices[2]!;
    const m0 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 0);
    const m1 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 1);
    const m2 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 2);

    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 0, v0, m0, m2, null, epsilon);
    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 1, m0, v1, m1, null, epsilon);
    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 2, m2, m1, v2, null, epsilon);
    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 3, m1, m2, m0, null, epsilon);

    return StochasticRadiosityElement.castElementArray(element.getRegularSubElements())!;
  }

  private static monteCarloRadiosityRegularSubdivideQuad(element: StochasticRadiosityElement, epsilon: number): StochasticRadiosityElement[] {
    const v0 = element.vertices[0]!;
    const v1 = element.vertices[1]!;
    const v2 = element.vertices[2]!;
    const v3 = element.vertices[3]!;
    const m0 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 0);
    const m1 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 1);
    const m2 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 2);
    const m3 = StochasticRadiosityElement.monteCarloRadiosityNewEdgeMidpointVertex(element, 3);
    const mm = StochasticRadiosityElement.monteCarloRadiosityNewMidpointVertex(element, m0, m2);

    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 0, v0, m0, mm, m3, epsilon);
    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 1, m0, v1, m1, mm, epsilon);
    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 2, m3, mm, m2, v3, epsilon);
    StochasticRadiosityElement.monteCarloRadiosityCreateSurfaceSubElement(element, 3, mm, m1, v2, m2, epsilon);

    return StochasticRadiosityElement.castElementArray(element.getRegularSubElements())!;
  }

  /**
Subdivides given triangle or quadrangle into four sub-elements if not yet
done so before. Returns the list of created sub-elements
*/
  public static stochasticRadiosityElementRegularSubdivideElement(
    element: StochasticRadiosityElement,
    epsilon: number
  ): StochasticRadiosityElement[] | null {
    if (element.getRegularSubElements() !== null) {
      return StochasticRadiosityElement.castElementArray(element.getRegularSubElements());
    }

    if (element.isCluster()) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
      return null;
    }

    if (element.patch!.getFace().hasJacobian()) {
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "galerkinElementRegularSubDivide", "irregular quadrilateral patches are not correctly handled (but you probably will not notice it)");
    }

    element.setRegularSubElements(new Array<Element | null>(4));
    switch (element.numberOfVertices) {
      case 3:
        StochasticRadiosityElement.monteCarloRadiosityRegularSubdivideTriangle(element, epsilon);
        break;
      case 4:
        StochasticRadiosityElement.monteCarloRadiosityRegularSubdivideQuad(element, epsilon);
        break;
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "galerkinElementRegularSubDivide", "invalid element: not 3 or 4 vertices");
        break;
    }
    return StochasticRadiosityElement.castElementArray(element.getRegularSubElements());
  }

  private static monteCarloRadiosityDestroyElement(elem: StochasticRadiosityElement | null): void {
    if (elem === null) {
      return;
    }
    if (elem.isCluster()) {
      ElementHierarchyState.activeState().nr_clusters--;
    }
    ElementHierarchyState.activeState().nr_elements--;

    if (elem.getIrregularSubElements() !== null) {
      elem.getIrregularSubElements()!.length = 0;
      elem.setIrregularSubElements(null);
    }

    if (elem.getRegularSubElements() !== null) {
      elem.setRegularSubElements(null);
    }

    Coefficientsmcrad.disposeCoefficients(elem);
  }

  private static monteCarloRadiosityDestroySurfaceElement(elem: StochasticRadiosityElement | null): void {
    if (elem === null) {
      return;
    }
    if (elem.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        StochasticRadiosityElement.monteCarloRadiosityDestroySurfaceElement(elem.getRegularSubElements()![i] as StochasticRadiosityElement);
      }
    }
    StochasticRadiosityElement.monteCarloRadiosityDestroyElement(elem);
  }

  public static stochasticRadiosityElementDestroy(elem: StochasticRadiosityElement): void {
    StochasticRadiosityElement.monteCarloRadiosityDestroySurfaceElement(elem);
  }

  public static stochasticRadiosityElementDestroyClusterHierarchy(top: StochasticRadiosityElement | null): void {
    if (top === null || !top.isCluster()) {
      return;
    }
    for (let i = 0; top.getIrregularSubElements() !== null && i < top.getIrregularSubElements()!.length; i++) {
      const element = top.getIrregularSubElements()![i] as StochasticRadiosityElement;
      if (element.isCluster()) {
        StochasticRadiosityElement.stochasticRadiosityElementDestroyClusterHierarchy(element);
      }
    }
    StochasticRadiosityElement.monteCarloRadiosityDestroyElement(top);
  }

  private static regularChild(child: StochasticRadiosityElement): boolean {
    return child.childNumber >= 0 && child.childNumber <= 3;
  }

  public static stochasticRadiosityElementPushRadiance(
    parent: StochasticRadiosityElement,
    child: StochasticRadiosityElement,
    parentRadiance: ColorRgbMutable[],
    childRadiance: ColorRgbMutable[]
  ): void {
    if (parent.isCluster() || child.basis!.size === 1) {
      childRadiance[0]!.add(childRadiance[0]!, parentRadiance[0]!);
    }
    else if (StochasticRadiosityElement.regularChild(child) && child.basis === parent.basis) {
      Basismcrad.filterColorDown(
        parentRadiance,
        child.basis!.regularFilter![child.childNumber]!,
        childRadiance,
        child.basis!.size
      );
    }
    else {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "stochasticRadiosityElementPushRadiance", "Not implemented for higher order approximations on irregular child elements or for different parent and child basis");
    }
  }

  public static stochasticRadiosityElementPushImportance(parentImportance: number[], childImportance: number[]): void {
    childImportance[0]! += parentImportance[0]!;
  }

  public static stochasticRadiosityElementPullRadiance(
    parent: StochasticRadiosityElement,
    child: StochasticRadiosityElement,
    parentRad: ColorRgbMutable[],
    childRad: ColorRgbMutable[]
  ): void {
    const areaFactor = child.getArea() / parent.getArea();
    if (parent.isCluster() || child.basis!.size === 1) {
      parentRad[0]!.addScaled(parentRad[0]!, areaFactor, childRad[0]!);
    }
    else if (StochasticRadiosityElement.regularChild(child) && child.basis === parent.basis) {
      Basismcrad.filterColorUp(
        childRad,
        child.basis!.regularFilter![child.childNumber]!,
        parentRad,
        child.basis!.size,
        areaFactor
      );
    }
    else {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "stochasticRadiosityElementPullRadiance", "Not implemented for higher order approximations on irregular child elements or for different parent and child basis");
    }
  }

  public static stochasticRadiosityElementPullImportance(
    parent: StochasticRadiosityElement,
    child: StochasticRadiosityElement,
    parentImportance: number[],
    childImportance: number[]
  ): void {
    parentImportance[0]! += child.getArea() / parent.getArea() * childImportance[0]!;
  }

  public static stochasticRadiosityElementColor(element: StochasticRadiosityElement): ColorRgbMutable {
    const color = new ColorRgbMutable();

    switch (StochasticRelaxation.activeState().show) {
      case WhatToShow.SHOW_TOTAL_RADIANCE:
      case WhatToShow.SHOW_INDIRECT_RADIANCE:
        color.setFromImmutable(ToneMap.radianceToRgb(
          StochasticRadiosityElement.stochasticRadiosityElementDisplayRadiance(element).toImmutable(),
          StochasticRelaxation.activeState().toneMapOptions!
        ));
        break;
      case WhatToShow.SHOW_IMPORTANCE: {
        let gray: number;

        if (element.importance > 1.0) {
          gray = 1.0;
        }
        else {
          gray = element.importance < 0.0 ? 0.0 : element.importance;
        }

        color.set(gray, gray, gray);
        break;
      }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "stochasticRadiosityElementColor", JavaString.format("Do not know what to display (StochasticRelaxation::activeState().show = %d)", StochasticRelaxation.activeState().show).toString());
        break;
    }

    return color;
  }

  private static vertexRadiance(v: RpkVertex): ColorRgbMutable {
    let count = 0;
    const radiance = new ColorRgbMutable();

    radiance.clear();
    for (let i = 0; v.radianceData !== null && i < v.radianceData.length; i++) {
      const element = v.radianceData[i]!;
      if (element.getClassName() !== ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY) {
        continue;
      }
      const elem = element as StochasticRadiosityElement;
      if (elem.getRegularSubElements() === null) {
        const elementRadiosity = StochasticRadiosityElement.stochasticRadiosityElementDisplayRadiance(elem);
        radiance.add(radiance, elementRadiosity);
        count++;
      }
    }

    if (count > 0) {
      radiance.scaleInverse(count, radiance);
    }

    return radiance;
  }

  /**
Same as above but for importance
*/
  private static vertexImportance(v: RpkVertex): number {
    let count = 0;
    let imp = 0.0;

    for (let i = 0; v.radianceData !== null && i < v.radianceData.length; i++) {
      const genericElement = v.radianceData[i]!;
      if (genericElement.getClassName() !== ElementTypes.ELEMENT_STOCHASTIC_RADIOSITY) {
        continue;
      }
      const element = genericElement as StochasticRadiosityElement;
      if (element.getRegularSubElements() === null) {
        imp += element.importance;
        count++;
      }
    }

    if (count > 0) {
      imp /= count;
    }

    return imp;
  }

  private static vertexColor(v: RpkVertex): ColorRgbMutable {
    switch (StochasticRelaxation.activeState().show) {
      case WhatToShow.SHOW_TOTAL_RADIANCE:
      case WhatToShow.SHOW_INDIRECT_RADIANCE:
        v.color.setFromImmutable(ToneMap.radianceToRgb(
          StochasticRadiosityElement.vertexRadiance(v).toImmutable(),
          StochasticRelaxation.activeState().toneMapOptions!
        ));
        break;
      case WhatToShow.SHOW_IMPORTANCE: {
        let gray = StochasticRadiosityElement.vertexImportance(v);
        if (gray > 1.0) {
          gray = 1.0;
        }
        if (gray < 0.0) {
          gray = 0.0;
        }
        v.color.set(gray, gray, gray);
        break;
      }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "vertexColor", JavaString.format("Do not know what to display (StochasticRelaxation::activeState().show = %d)", StochasticRelaxation.activeState().show).toString());
        break;
    }

    return v.color;
  }

  /**
Compute new vertex colors
*/
  public static stochasticRadiosityElementComputeNewVertexColors(element: Element): void {
    const stochasticRadiosityElement = element as StochasticRadiosityElement;
    StochasticRadiosityElement.vertexColor(stochasticRadiosityElement.vertices[0]!);
    StochasticRadiosityElement.vertexColor(stochasticRadiosityElement.vertices[1]!);
    StochasticRadiosityElement.vertexColor(stochasticRadiosityElement.vertices[2]!);
    if (stochasticRadiosityElement.numberOfVertices > 3) {
      StochasticRadiosityElement.vertexColor(stochasticRadiosityElement.vertices[3]!);
    }
  }

  public static stochasticRadiosityElementAdjustTVertexColors(element: Element): void {
    const stochasticRadiosityElement = element as StochasticRadiosityElement;
    const m: Array<RpkVertex | null> = [null, null, null, null];
    let n = 0;
    for (let i = 0; i < stochasticRadiosityElement.numberOfVertices; i++) {
      m[i] = StochasticRadiosityElement.stochasticRadiosityElementEdgeMidpointVertex(stochasticRadiosityElement, i);
      if (m[i] !== null) {
        n++;
      }
    }

    if (n > 0) {
      const color = StochasticRadiosityElement.stochasticRadiosityElementColor(stochasticRadiosityElement);
      for (let i = 0; i < stochasticRadiosityElement.numberOfVertices; i++) {
        if (m[i] !== null) {
          m[i]!.color.r = (m[i]!.color.r + color.r) * 0.5;
          m[i]!.color.g = (m[i]!.color.g + color.g) * 0.5;
          m[i]!.color.b = (m[i]!.color.b + color.b) * 0.5;
        }
      }
    }
  }

  public static stochasticRadiosityElementDisplayRadiance(elem: StochasticRadiosityElement): ColorRgbMutable {
    const radiance = new ColorRgbMutable();
    radiance.subtract(elem.getRadiance()![0]!, elem.sourceRad);

    if (StochasticRelaxation.activeState().show !== WhatToShow.SHOW_INDIRECT_RADIANCE) {
      radiance.add(radiance, elem.sourceRad);
      if (StochasticRelaxation.activeState().indirectOnly !== 0 || StochasticRelaxation.activeState().doNonDiffuseFirstShot !== 0) {
        radiance.add(radiance, elem.getEd());
      }
    }
    return radiance;
  }

  public static stochasticRadiosityElementDisplayRadianceAtPoint(
    elem: StochasticRadiosityElement,
    u: number,
    v: number,
    smoothShading: boolean
  ): ColorRgbMutable {
    let radiance = new ColorRgbMutable();
    if (elem.basis!.size === 1) {
      if (smoothShading) {
        const rad: ColorRgbMutable[] = [new ColorRgbMutable(), new ColorRgbMutable(), new ColorRgbMutable(), new ColorRgbMutable()];
        for (let i = 0; i < elem.numberOfVertices; i++) {
          rad[i] = StochasticRadiosityElement.vertexRadiance(elem.vertices[i]!);
        }
        switch (elem.numberOfVertices) {
          case 3:
            radiance.interpolateBarycentric(rad[0]!, rad[1]!, rad[2]!, u, v);
            break;
          case 4:
            radiance.interpolateBiLinear(rad[0]!, rad[1]!, rad[2]!, rad[3]!, u, v);
            break;
          default:
            VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "stochasticRadiosityElementDisplayRadianceAtPoint", "can only handle triangular or quadrilateral elements");
            break;
        }
      }
      else {
        radiance = StochasticRadiosityElement.stochasticRadiosityElementDisplayRadiance(elem);
      }
    }
    else {
      radiance = Basismcrad.colorAtUv(elem.basis!, elem.getRadiance()!, u, v);
      if (StochasticRelaxation.activeState().show === WhatToShow.SHOW_INDIRECT_RADIANCE) {
        radiance.subtract(radiance, elem.sourceRad);
      }
    }
    return radiance;
  }

  public getPatch(): Patch | null {
    return this.patch;
  }

  public setPatch(inPatch: Patch): void {
    this.patch = inPatch;
  }

  public getGeometry(): RpkGeometry | null {
    return this.geometry;
  }

  public setGeometry(inGeometry: RpkGeometry): void {
    this.geometry = inGeometry;
  }

  private static castElementArray(array: Array<Element | null> | null): StochasticRadiosityElement[] | null {
    if (array === null) {
      return null;
    }
    const out = new Array<StochasticRadiosityElement>(array.length);
    for (let i = 0; i < array.length; i++) {
      out[i] = array[i] as StochasticRadiosityElement;
    }
    return out;
  }
}
