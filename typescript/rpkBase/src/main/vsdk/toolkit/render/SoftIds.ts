/**
Software ID rendering: because hardware ID rendering is tricky due to frame buffer
formats, etc.
*/
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { PolygonVisibilityBuffer } from "@vitral/base/vsdk/toolkit/render/raster/polygonScanConverter/PolygonVisibilityBuffer";
import type { Camera } from "@vitral/base/vsdk/toolkit/environment/camera/Camera";
import { Scene } from "../scene/Scene";
import { Patch } from "../environment/geometry/elements/Patch";
import { ToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { FaceIndexSample, type FaceVisibilityBuffer } from "./FaceVisibilityBuffer";

export class SoftIds {
  private constructor() {
  }

  private static drawPatch(
    patch: Patch,
    camera: Camera,
    backfaceCulling: boolean,
    target: FaceVisibilityBuffer,
    vertices: Vector3Dd[],
    epsilon: number,
  ): void {
    if (backfaceCulling &&
      patch.getNormal().dotProduct(camera.getPosition()) + patch.getPlaneConstant() < epsilon) {
      return;
    }

    const count = patch.numberOfVertices;
    for (let i = 0; i < count; i++) {
      vertices[i] = patch.vertex[i]!.point;
    }
    target.drawPolygon(count, vertices, new FaceIndexSample(patch.getFaceIndex()));
  }

  /** Renders into a cleared target with the camera's dimensions and full viewport. */
  public static renderVisibleFaces(scene: Scene, backfaceCulling: boolean, target: FaceVisibilityBuffer, epsilon: number): void {
    const camera = scene.camera!;
    target.setTransform(camera.calculateProjectionMatrix());

    // TypeScript: the vertices of the patch drawn, reused from one patch to the next
    const vertices = new Array<Vector3Dd>(4);
    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      const patch = scene.patchList[i];
      if (patch !== null && patch !== undefined) {
        SoftIds.drawPatch(patch, camera, backfaceCulling, target, vertices, epsilon);
      }
    }
  }

  /**
  Legacy patch ID export. Zero represents the background.
  */
  public static softRenderIds(width: number[], height: number[], scene: Scene, backfaceCulling: boolean, epsilon: number): number[] {
    const target: FaceVisibilityBuffer = new PolygonVisibilityBuffer<FaceIndexSample>(
      globalThis.Math.trunc(scene.camera!.getViewportXSize()), globalThis.Math.trunc(scene.camera!.getViewportYSize()), new FaceIndexSample());
    SoftIds.renderVisibleFaces(scene, backfaceCulling, target, epsilon);

    width[0] = target.getWidth();
    height[0] = target.getHeight();
    const ids = new Array<number>(width[0] * height[0]);
    for (let y = 0; y < height[0]; y++) {
      const rowStart = y * width[0];
      for (let x = 0; x < width[0]; x++) {
        const face = target.getSample(x, y);
        ids[rowStart + x] = face.isBackground() ? 0 : scene.getFace(face.getIndex()).id;
      }
    }
    return ids;
  }

  /**
  Renders in memory an image of m lines of n pixels at column x on row y (= lower
  left corner of image, relative to the lower left corner of the window)
  */
  public static softRenderPixels(width: number, height: number, rgb: ColorRgbMutable[], toneMapOptions: ToneMappingContext): void {
    const rowLength = ((4 * width * Uint8Array.BYTES_PER_ELEMENT + 7) & ~7);
    const c = new Uint8Array(height * rowLength + 8);

    for (let j = 0; j < height; j++) {
      const rowRgbStart = j * width;
      const rowStart = j * rowLength;
      for (let i = 0; i < width; i++) {
        const correctedRgb = new ColorRgbMutable(
          rgb[rowRgbStart + i]!.getRed(),
          rgb[rowRgbStart + i]!.getGreen(),
          rgb[rowRgbStart + i]!.getBlue()
        );
        correctedRgb.setFromImmutable(ToneMap.toneMappingGammaCorrection(correctedRgb.toImmutable(), toneMapOptions));
        const pixelOffset = rowStart + 4 * i;
        c[pixelOffset] = globalThis.Math.trunc(correctedRgb.getRed() * 255.0) & 0xFF;
        c[pixelOffset + 1] = globalThis.Math.trunc(correctedRgb.getGreen() * 255.0) & 0xFF;
        c[pixelOffset + 2] = globalThis.Math.trunc(correctedRgb.getBlue() * 255.0) & 0xFF;
        c[pixelOffset + 3] = 255;
      }
    }
  }
}
