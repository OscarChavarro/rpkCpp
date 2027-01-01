import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Matrix2x2 } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Matrix2x2";
import { ElementFlags } from "./ElementFlags";

export class RpkElement {
  private id: number;
  private selfEmittedRadiance: ColorRgbMutable;
  private diffuseReflectance: ColorRgbMutable;
  private radiance: ColorRgbMutable[] | null;
  private receivedRadiance: ColorRgbMutable[] | null;
  private unShotRadiance: ColorRgbMutable[] | null;
  private area: number;
  private className: number;
  private flags: number;

  private parent: RpkElement | null;
  private regularSubElements: Array<RpkElement | null> | null;
  private irregularSubElements: RpkElement[] | null;
  private transformToParent: Matrix2x2 | null;

  public constructor() {
    this.id = 0;
    this.selfEmittedRadiance = new ColorRgbMutable();
    this.diffuseReflectance = new ColorRgbMutable();
    this.radiance = null;
    this.receivedRadiance = null;
    this.unShotRadiance = null;
    this.area = 0.0;
    this.className = 0;
    this.flags = 0x00;

    this.parent = null;
    this.regularSubElements = null;
    this.irregularSubElements = null;
    this.transformToParent = null;

    this.selfEmittedRadiance.clear();
    this.diffuseReflectance.clear();
  }

  public getId(): number {
    return this.id;
  }

  public setId(value: number): void {
    this.id = value;
  }

  public getEd(): ColorRgbMutable {
    return this.selfEmittedRadiance;
  }

  public setEd(value: ColorRgbMutable): void {
    this.selfEmittedRadiance = value;
  }

  public getRd(): ColorRgbMutable {
    return this.diffuseReflectance;
  }

  public setRd(value: ColorRgbMutable): void {
    this.diffuseReflectance = value;
  }

  public getRadiance(): ColorRgbMutable[] | null {
    return this.radiance;
  }

  public setRadiance(value: ColorRgbMutable[] | null): void {
    this.radiance = value;
  }

  public getReceivedRadiance(): ColorRgbMutable[] | null {
    return this.receivedRadiance;
  }

  public setReceivedRadiance(value: ColorRgbMutable[] | null): void {
    this.receivedRadiance = value;
  }

  public getUnShotRadiance(): ColorRgbMutable[] | null {
    return this.unShotRadiance;
  }

  public setUnShotRadiance(value: ColorRgbMutable[] | null): void {
    this.unShotRadiance = value;
  }

  public getArea(): number {
    return this.area;
  }

  public setArea(value: number): void {
    this.area = value;
  }

  public getClassName(): number {
    return this.className;
  }

  public setClassName(value: number): void {
    this.className = value;
  }

  public getFlags(): number {
    return this.flags;
  }

  public setFlags(value: number): void {
    this.flags = value;
  }

  public getParent(): RpkElement | null {
    return this.parent;
  }

  public setParent(value: RpkElement | null): void {
    this.parent = value;
  }

  public getRegularSubElements(): Array<RpkElement | null> | null {
    return this.regularSubElements;
  }

  public setRegularSubElements(value: Array<RpkElement | null> | null): void {
    this.regularSubElements = value;
  }

  public getIrregularSubElements(): RpkElement[] | null {
    return this.irregularSubElements;
  }

  public setIrregularSubElements(value: RpkElement[] | null): void {
    this.irregularSubElements = value;
  }

  public getTransformToParent(): Matrix2x2 | null {
    return this.transformToParent;
  }

  public setTransformToParent(value: Matrix2x2 | null): void {
    this.transformToParent = value;
  }

  public isCluster(): boolean {
    return (this.getFlags() & ElementFlags.IS_CLUSTER_MASK) !== 0;
  }

  public topTransform(): Matrix2x2 | null {
    // The C++ `Matrix2x2 *transform` output is the returned transform
    if (this.transformToParent === null) {
      return null;
    }

    let windowElement: RpkElement | null = this;
    let transform: Matrix2x2 = windowElement.transformToParent as Matrix2x2;

    do {
      windowElement = windowElement.parent;
      if (windowElement !== null && windowElement.transformToParent !== null) {
        transform = windowElement.transformToParent.multiply(transform);
      }
    } while (windowElement !== null && windowElement.transformToParent !== null);

    return transform;
  }

  public traverseAllLeafElements(traversalCallbackFunction: (element: RpkElement) => void): void {
    const regular = this.getRegularSubElements();
    for (let i = 0; this.irregularSubElements !== null && i < this.irregularSubElements.length; i++) {
      this.irregularSubElements[i]?.traverseAllLeafElements(traversalCallbackFunction);
    }

    if (regular !== null) {
      for (let i = 0; i < 4; i++) {
        regular[i]?.traverseAllLeafElements(traversalCallbackFunction);
      }
    }

    if (this.irregularSubElements === null && regular === null) {
      traversalCallbackFunction(this);
    }
  }

  public traverseClusterLeafElements(traversalCallbackFunction: (element: RpkElement) => void): void {
    const regular = this.getRegularSubElements();
    if (this.isCluster()) {
      for (let i = 0; this.irregularSubElements !== null && i < this.irregularSubElements.length; i++) {
        this.irregularSubElements[i]?.traverseClusterLeafElements(traversalCallbackFunction);
      }
    }
    else if (regular !== null) {
      for (let i = 0; i < 4; i++) {
        regular[i]?.traverseClusterLeafElements(traversalCallbackFunction);
      }
    }
    else {
      traversalCallbackFunction(this);
    }
  }

  public isLeaf(): boolean {
    const regular = this.getRegularSubElements();
    return regular === null
      && (this.irregularSubElements === null || this.irregularSubElements.length === 0);
  }

  public childContainingElement(descendant: RpkElement | null): RpkElement | null {
    while (descendant !== null && descendant.parent !== this) {
      descendant = descendant.parent;
    }
    if (descendant === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "RpkElement::childContainingElement", "descendant is not a descendant of parent");
    }
    return descendant;
  }

  public traverseAllChildren(traversalCallbackFunction: (element: RpkElement) => void): boolean {
    const regular = this.getRegularSubElements();
    if (this.isCluster()) {
      for (let i = 0; this.irregularSubElements !== null && i < this.irregularSubElements.length; i++) {
        const child = this.irregularSubElements[i];
        if (child !== undefined) {
          traversalCallbackFunction(child);
        }
      }
      return true;
    }
    else if (regular !== null) {
      for (let i = 0; i < 4; i++) {
        if (regular[i] !== null) {
          traversalCallbackFunction(regular[i] as RpkElement);
        }
      }
      return true;
    }
    return false;
  }
}
