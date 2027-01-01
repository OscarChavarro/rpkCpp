import { String as JavaString } from "@vitral/base/java/lang/String";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { PolygonVisibilityBuffer } from "@vitral/base/vsdk/toolkit/render/raster/polygonScanConverter/PolygonVisibilityBuffer";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { Scene } from "../scene/Scene";
import { Patch } from "../environment/geometry/elements/Patch";
import { Canvas } from "./Canvas";
import { FaceIndexSample, type FaceVisibilityBuffer } from "./FaceVisibilityBuffer";
import { SoftIds } from "./SoftIds";

/**
Routines dealing with view potential. In analogy with [SMIT1992] Smits,
"Importance-driven Radiosity", SIGGRAPH '92, we call the integral of
potential over surface area "importance"
*/
export class Potential {
  private constructor() {
  }

  /**
  Updates directly received potential for all patches
  */
  public static updateDirectPotential(scene: Scene, backfaceCulling: boolean, epsilon: number): void {
    Canvas.canvasPushMode();

    const raySampler = new CameraRaySampler(scene.camera!);
    const target: FaceVisibilityBuffer = new PolygonVisibilityBuffer<FaceIndexSample>(
      globalThis.Math.trunc(scene.camera!.getViewportXSize()), globalThis.Math.trunc(scene.camera!.getViewportYSize()), new FaceIndexSample());
    SoftIds.renderVisibleFaces(scene, backfaceCulling, target, epsilon);
    const x = [target.getWidth()];
    const y = [target.getHeight()];

    Canvas.canvasPullMode();

    let lostPixels = 0;

    const maximumPatchId = Patch.getNextId() - 1;
    const id2patch = new Array<Patch | null>(maximumPatchId + 1).fill(null);
    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      const patch = scene.patchList[i]!;
      id2patch[patch.id] = patch;
    }

    // Allocate space for an array to hold the new direct potential of the patches
    const newDirectImportance = new Float64Array(maximumPatchId + 1);

    // h and v are the horizontal resp. vertical distance between two
    // neighboring pixels on the screen at distance 1 from the eye
    const h = raySampler.getViewPlaneWidth() / x[0]!;
    const v = raySampler.getViewPlaneHeight() / y[0]!;
    const pixelArea = h * v;

    // Row j of the target counts from the bottom of the image
    for (let j = y[0]! - 1; j >= 0; j--) {
      const viewportY = (y[0]! - 1 - j) + 0.5;
      for (let i = 0; i < x[0]!; i++) {
        const face = target.getSample(i, j);
        const theId = face.isBackground() ? 0 : scene.getFace(face.getIndex()).id & 0x00ffffff;

        if (theId > 0 && theId <= maximumPatchId) {
          let pixDir = new Vector3Dd();
          pixDir = raySampler.generateDirection(i + 0.5, viewportY);

          // Delta_importance = (cosine of the angle between the direction to
          // the pixel and the viewing direction, over the distance from the
          // eye point to the pixel) squared, times area of the pixel
          let deltaImportance = raySampler.getFront().dotProduct(pixDir) / pixDir.dotProduct(pixDir);
          deltaImportance = deltaImportance * (deltaImportance * pixelArea);
          newDirectImportance[theId] = newDirectImportance[theId]! + deltaImportance;
        }
        else if (theId > maximumPatchId) {
          lostPixels++;
        }
      }
    }

    if (lostPixels > 0) {
      Logger.reportMessage(null, Logger.WARNING, "", JavaString.format("%d lost pixels", lostPixels).toString());
    }

    const directPotentials = scene.getDirectPotentials()!;
    let maximumPotential = 0.0;
    let maximumImportance = 0.0;
    for (let i = 1; i <= maximumPatchId; i++) {
      const patch = id2patch[i]!;
      if (patch !== null) {
        const faceIndex = patch.getFaceIndex();
        directPotentials.set(faceIndex, newDirectImportance[i]! / patch.getArea());

        if (directPotentials.get(faceIndex) > maximumPotential) {
          maximumPotential = directPotentials.get(faceIndex);
        }
        if (newDirectImportance[i]! > maximumImportance) {
          maximumImportance = newDirectImportance[i]!;
        }
      }
    }
    directPotentials.setMaximums(maximumPotential, maximumImportance);
  }

  private static softUpdateDirectVisibility(scene: Scene, backfaceCulling: boolean, epsilon: number): void {
    const t = process.hrtime.bigint();

    const target: FaceVisibilityBuffer = new PolygonVisibilityBuffer<FaceIndexSample>(
      globalThis.Math.trunc(scene.camera!.getViewportXSize()), globalThis.Math.trunc(scene.camera!.getViewportYSize()), new FaceIndexSample());
    SoftIds.renderVisibleFaces(scene, backfaceCulling, target, epsilon);

    const faceVisibility = scene.getFaceVisibility()!;
    for (let i = 0; i < faceVisibility.getNumberOfFaces(); i++) {
      faceVisibility.setVisible(i, false);
    }
    for (let y = 0; y < target.getHeight(); y++) {
      for (let x = 0; x < target.getWidth(); x++) {
        const face = target.getSample(x, y);
        if (!face.isBackground()) {
          faceVisibility.setVisible(face.getIndex(), true);
        }
      }
    }

    const elapsedSec = Number(process.hrtime.bigint() - t) / 1_000_000_000.0;
    process.stderr.write(`Determining visible patches in software took ${elapsedSec} sec\n`);
  }

  /**
  Updates view visibility status of all patches
  */
  public static updateDirectVisibility(scene: Scene, backfaceCulling: boolean, epsilon: number): void {
    Canvas.canvasPushMode();
    Potential.softUpdateDirectVisibility(scene, backfaceCulling, epsilon);
    Canvas.canvasPullMode();
  }
}
