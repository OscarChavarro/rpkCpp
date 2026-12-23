import { PrintStream } from "@vitral/base/java/io/PrintStream";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Vector3DPrinter } from "@vitral/base/vsdk/toolkit/io/wrapper/Vector3DPrinter";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { BsdfComp } from "./BsdfComp";
import { PathRayType } from "./PathRayType";

export class SimpleRaytracingPathNode {
  public static multipleImportanceSampling(a: number): number {
    return a * a;
  }

  public hit: RpkRayHit;
  public inDirT: Vector3Dd;
  public inDirF: Vector3Dd;
  public normal: Vector3Dd;

  public geometricFactor: number;
  public pdfFromPrev: number;
  public pdfFromNext: number;
  public rrPdfFromNext: number;
  public accumulatedRussianRouletteFactors: number;

  public bsdfEval: ColorRgbMutable;
  public bsdfComp: BsdfComp;

  public usedComponents: number;
  public accUsedComponents: number;

  public useBsdf: PhongMaterial | null;
  public inBsdf: PhongMaterial | null;
  public outBsdf: PhongMaterial | null;
  public rayType: PathRayType;
  public depth: number;

  private nextNode: SimpleRaytracingPathNode | null;
  private previousNode: SimpleRaytracingPathNode | null;

  public constructor() {
    this.hit = new RpkRayHit();
    this.inDirT = new Vector3Dd();
    this.inDirF = new Vector3Dd();
    this.normal = new Vector3Dd();

    this.geometricFactor = 0.0;
    this.pdfFromPrev = 0.0;
    this.pdfFromNext = 0.0;
    this.rrPdfFromNext = 0.0;
    this.accumulatedRussianRouletteFactors = 0.0;

    this.bsdfEval = new ColorRgbMutable();
    this.bsdfComp = new BsdfComp();

    this.usedComponents = 0;
    this.accUsedComponents = 0;
    this.useBsdf = null;
    this.inBsdf = null;
    this.outBsdf = null;
    this.rayType = PathRayType.STARTS;
    this.depth = 0;

    this.nextNode = null;
    this.previousNode = null;
  }

  public next(): SimpleRaytracingPathNode | null {
    return this.nextNode;
  }

  public previous(): SimpleRaytracingPathNode | null {
    return this.previousNode;
  }

  public setNext(node: SimpleRaytracingPathNode | null): void {
    this.nextNode = node;
  }

  public setPrevious(node: SimpleRaytracingPathNode | null): void {
    this.previousNode = node;
  }

  public attach(node: SimpleRaytracingPathNode): void {
    this.nextNode = node;
    node.setPrevious(this);
  }

  public ensureNext(): void {
    if (this.nextNode === null) {
      this.attach(new SimpleRaytracingPathNode());
    }
  }

  public print(out: PrintStream | null): void {
    if (out === null) {
      return;
    }

    out.printf("Path node at depth %d\n", this.depth);
    out.printf("Pos : ");
    Vector3DPrinter.print(this.hit.getPoint(), out);
    out.printf("\n");
    out.printf("Norm: ");
    Vector3DPrinter.print(this.normal, out);
    out.printf("\n");
    if (this.previousNode !== null) {
      out.printf("InF: ");
      Vector3DPrinter.print(this.inDirF, out);
      out.printf("\n");
      out.printf("Cos in  %f\n", this.normal.dotProduct(this.inDirF));
      const patch = this.hit.getPatch();
      if (patch !== null) {
        out.printf("GCos in %f\n", patch.getNormal().dotProduct(this.inDirF));
      }
    }
    if (this.nextNode !== null) {
      out.printf("OutF: ");
      Vector3DPrinter.print(this.nextNode.inDirT, out);
      out.printf("\n");
      out.printf("Cos out %f\n", this.normal.dotProduct(this.nextNode.inDirT));
      const patch = this.hit.getPatch();
      if (patch !== null) {
        out.printf("GCos out %f\n", patch.getNormal().dotProduct(this.nextNode.inDirT));
      }
    }
  }

  protected GetMatchingNode(): SimpleRaytracingPathNode | null {
    const thisBsdf = this.useBsdf;
    let backHits = 1;
    let tmpNode = this.previous();
    let matchedNode: SimpleRaytracingPathNode | null = null;

    while (tmpNode !== null && backHits > 0) {
      switch (tmpNode.rayType) {
        case PathRayType.ENTERS: {
          const hitPatch = tmpNode.hit.getPatch();
          const hitBsdf = hitPatch !== null ? hitPatch.material : null;
          if (hitBsdf === thisBsdf) {
            backHits--;
          }
          break;
        }
        case PathRayType.LEAVES:
          if (tmpNode.inBsdf === thisBsdf) {
            backHits++;
          }
          break;
        case PathRayType.REFLECTS:
          break;
        default:
          VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CPathNode::GetMatchingNode", "Wrong ray type in path");
      }

      matchedNode = tmpNode;
      tmpNode = tmpNode.previous();
    }

    return backHits === 0 ? matchedNode : null;
  }

  public getPreviousBsdf(): PhongMaterial | null {
    if ((this.hit.getFlags() & RayHitFlag.BACK) === 0) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CPathNode::getPreviousBsdf", "Last node not a back hit");
      return this.inBsdf;
    }

    const patch = this.hit.getPatch();
    const patchBsdf = patch !== null ? patch.material : null;
    if (patchBsdf !== this.inBsdf) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CPathNode::GetPreviousBtdf", "Last back hit has wrong bsdf");
    }

    const matchedNode = this.GetMatchingNode();

    if (matchedNode === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CPathNode::GetPreviousBtdf", "No corresponding entering ray");
      return this.inBsdf;
    }

    return matchedNode.inBsdf;
  }

  public assignBsdfAndNormal(): void {
    const patch = this.hit.getPatch();
    if (patch === null) {
      // Invalid node
      return;
    }

    this.normal = this.hit.getNormal();

    this.useBsdf = patch.material;

    if ((this.hit.getFlags() & RayHitFlag.FRONT) !== 0) {
      this.outBsdf = this.useBsdf;
    }
    else {
      this.outBsdf = this.getPreviousBsdf();
    }
  }

  public ends(): boolean {
    return this.rayType === PathRayType.STOPS || this.rayType === PathRayType.ENVIRONMENT;
  }
}
