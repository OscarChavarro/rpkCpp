import { PrintStream } from "@vitral/base/java/io/PrintStream";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3DPrinter } from "@vitral/base/vsdk/toolkit/io/wrapper/Vector3DPrinter";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { BsdfComp } from "./BsdfComp";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { PathVertex } from "@vitral/base/vsdk/toolkit/render/sampling/PathVertex";

/**
Class definition of path nodes. These node are building blocks of paths.
and contain necessary information for raytracing-like algorithms: the vertex
of VITRAL (directions, densities, scattering value) with the RenderPark hit,
the media around it and the links of the path
*/
export class SimpleRaytracingPathNode extends PathVertex {
  public hit: RpkRayHit;
  public bsdfComp: BsdfComp;

  public useBsdf: PhongMaterial | null; // bsdf used for scattering
  public inBsdf: PhongMaterial | null; // Medium of incoming ray
  public outBsdf: PhongMaterial | null; // Medium of a possible transmitted ray (other side of normal)

  private nextNode: SimpleRaytracingPathNode | null;
  private previousNode: SimpleRaytracingPathNode | null;

  public constructor() {
    super();
    this.hit = new RpkRayHit();
    this.bsdfComp = new BsdfComp();

    this.useBsdf = null;
    this.inBsdf = null;
    this.outBsdf = null;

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

    out.printf("Path node at depth %d\n", this.getDepth());
    out.printf("Pos : ");
    Vector3DPrinter.print(this.hit.getPoint(), out);
    out.printf("\n");
    out.printf("Norm: ");
    Vector3DPrinter.print(this.getNormal(), out);
    out.printf("\n");
    if (this.previousNode !== null) {
      out.printf("InF: ");
      Vector3DPrinter.print(this.getInDirF(), out);
      out.printf("\n");
      out.printf("Cos in  %f\n", this.getNormal().dotProduct(this.getInDirF()));
      const patch = this.hit.getPatch();
      if (patch !== null) {
        out.printf("GCos in %f\n", patch.getNormal().dotProduct(this.getInDirF()));
      }
    }
    if (this.nextNode !== null) {
      out.printf("OutF: ");
      Vector3DPrinter.print(this.nextNode.getInDirT(), out);
      out.printf("\n");
      out.printf("Cos out %f\n", this.getNormal().dotProduct(this.nextNode.getInDirT()));
      const patch = this.hit.getPatch();
      if (patch !== null) {
        out.printf("GCos out %f\n", patch.getNormal().dotProduct(this.nextNode.getInDirT()));
      }
    }
  }

  protected GetMatchingNode(): SimpleRaytracingPathNode | null {
    const thisBsdf = this.useBsdf;
    let backHits = 1;
    let tmpNode = this.previous();
    let matchedNode: SimpleRaytracingPathNode | null = null;

    while (tmpNode !== null && backHits > 0) {
      switch (tmpNode.getRayType()) {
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

    this.setNormal(this.hit.getNormal());

    this.useBsdf = patch.material;

    if ((this.hit.getFlags() & RayHitFlag.FRONT) !== 0) {
      this.outBsdf = this.useBsdf;
    }
    else {
      this.outBsdf = this.getPreviousBsdf();
    }
  }

  public ends(): boolean {
    return this.getRayType() === PathRayType.STOPS || this.getRayType() === PathRayType.ENVIRONMENT;
  }
}
