import { PolygonVisibilityBuffer } from "@vitral/base/vsdk/toolkit/render/raster/polygonScanConverter/PolygonVisibilityBuffer";
import { Scene } from "../Scene";
import { Patch } from "../../environment/geometry/elements/Patch";
import { FaceIndexSample, type FaceVisibilityBuffer } from "../../render/FaceVisibilityBuffer";
import { SoftIds } from "../../render/SoftIds";

export class SoftIdsWrapper {
  private readonly scene: Scene;
  private readonly target: FaceVisibilityBuffer;

  public constructor(inScene: Scene, backfaceCulling: boolean, epsilon: number) {
    this.scene = inScene;
    this.target = new PolygonVisibilityBuffer<FaceIndexSample>(
      globalThis.Math.trunc(this.scene.camera!.getViewportXSize()), globalThis.Math.trunc(this.scene.camera!.getViewportYSize()), new FaceIndexSample());
    SoftIds.renderVisibleFaces(this.scene, backfaceCulling, this.target, epsilon);
  }

  public getSize(width: number[] | null, height: number[] | null): void {
    if (width !== null && width.length > 0) {
      width[0] = this.target.getWidth();
    }
    if (height !== null && height.length > 0) {
      height[0] = this.target.getHeight();
    }
  }

  public getPatchAtPixel(x: number, y: number): Patch | null {
    const face = this.target.getSample(x, this.target.getHeight() - 1 - y);
    return face.isBackground() ? null : this.scene.getFace(face.getIndex());
  }
}
