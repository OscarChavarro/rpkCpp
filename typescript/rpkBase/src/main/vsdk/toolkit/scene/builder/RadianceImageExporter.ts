import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { RadianceMethod } from "../RadianceMethod";
import { Scene } from "../Scene";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { ScreenBuffer } from "./ScreenBuffer";
import { SoftIdsWrapper } from "./SoftIdsWrapper";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class RadianceImageExporter {
  private constructor() {
  }

  public static exportImage(
    fileName: string,
    outputStream: OutputStream | null,
    isPipe: number,
    scene: Scene | null,
    radianceMethod: RadianceMethod,
    toneMapOptions: ToneMappingContext | null,
    smoothShading: boolean,
    backfaceCulling: boolean,
    epsilon: number
  ): void {
    if (outputStream === null || scene === null || scene.camera === null) {
      return;
    }

    if (toneMapOptions === null) {
      Logger.reportMessage(null, Logger.ERROR, "RadianceImageExporter::exportImage", "Tone mapping context not provided for image export");
      return;
    }

    const raySampler = new CameraRaySampler(scene.camera);
    const screenBuffer = new ScreenBuffer(null, raySampler, toneMapOptions);
    const idRenderer = new SoftIdsWrapper(scene, backfaceCulling, epsilon);

    const width = [0];
    const height = [0];
    idRenderer.getSize(width, height);
    if (width[0] !== screenBuffer.getHRes() || height[0] !== screenBuffer.getVRes()) {
      Logger.reportMessage(null, Logger.ERROR, "RadianceImageExporter::exportImage", "ID buffer size does not match screen size");
      return;
    }

    for (let y = 0; y < height[0]; y++) {
      for (let x = 0; x < width[0]; x++) {
        const patch = idRenderer.getPatchAtPixel(x, y);
        if (patch !== null) {
          const radiance = RadianceImageExporter.getRadianceAtPixel(
            screenBuffer,
            raySampler,
            x,
            y,
            patch,
            radianceMethod,
            smoothShading, epsilon
          );
          screenBuffer.add(x, y, radiance);
        }
      }
    }

    const imageOutputTarget = ImageOutputTarget.create(fileName, outputStream, isPipe);
    if (imageOutputTarget === null) {
      return;
    }

    screenBuffer.writeFile(imageOutputTarget);
  }

  private static clipUv(numberOfVertices: number, u: number[], v: number[], epsilon: number): void {
    if (u[0]! > 1.0 - epsilon) {
      u[0]! = 1.0 - epsilon;
    }
    if (v[0]! > 1.0 - epsilon) {
      v[0]! = 1.0 - epsilon;
    }
    if (numberOfVertices === 3 && (u[0]! + v[0]!) > 1.0 - epsilon) {
      if (u[0]! > v[0]!) {
        u[0]! = 1.0 - v[0]! - epsilon;
      }
      else {
        v[0]! = 1.0 - u[0]! - epsilon;
      }
    }
    if (u[0]! < epsilon) {
      u[0]! = epsilon;
    }
    if (v[0]! < epsilon) {
      v[0]! = epsilon;
    }
  }

  private static getRadianceAtPixel(
    screenBuffer: ScreenBuffer | null,
    camera: CameraRaySampler | null,
    x: number,
    y: number,
    patch: Patch | null,
    radianceMethod: RadianceMethod | null,
    smoothShading: boolean,
    epsilon: number
  ): ColorRgbMutable {
    const radiance = new ColorRgbMutable();
    radiance.clear();

    if (screenBuffer === null || camera === null || patch === null || radianceMethod === null) {
      return radiance;
    }

    let rayDirection = screenBuffer.getPixelVector(x, y);
    rayDirection = rayDirection.normalized(epsilon);

    const denominator = patch.getNormal().dotProduct(rayDirection);
    if (denominator <= epsilon && denominator >= -epsilon) {
      return radiance;
    }

    const distance = -(patch.getNormal().dotProduct(camera.getEyePosition()) + patch.getPlaneConstant()) / denominator;
    let hitPoint = new Vector3Dd();
    hitPoint = camera.getEyePosition().add(rayDirection.multiply(distance));

    const u = [0.0];
    const v = [0.0];
    patch.uv(hitPoint, u, v);
    RadianceImageExporter.clipUv(patch.numberOfVertices, u, v, epsilon);

    const eyeDirection = new Vector3Dd(-rayDirection.x(), -rayDirection.y(), -rayDirection.z());
    return radianceMethod.getRadiance(camera, patch, u[0]!, v[0]!, eyeDirection, smoothShading, epsilon);
  }
}
