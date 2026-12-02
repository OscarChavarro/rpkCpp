/**
Ray casting using the polygon visibility buffer for rendering Patch pointers into
a software frame buffer directly.
*/

import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { RendererConfiguration } from "../../material/RendererConfiguration";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "vitral/dist/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Statistics } from "../../common/statistics/Statistics";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import { RayTracer } from "../common/RayTracer";
import { ScreenBuffer } from "../../render/ScreenBuffer";
import { SoftIdsWrapper } from "../../render/SoftIdsWrapper";
import { Camera } from "../../scene/Camera";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { Scene } from "../../scene/Scene";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";

export class RayCaster extends RayTracer {
  private static rayCaster: RayCaster | null = null;
  private static readonly NAME = "Ray Casting";
  private screenBuffer: ScreenBuffer;
  private doDeleteScreen: boolean;

  public constructor(inScreen: ScreenBuffer | null, defaultCamera: Camera | null, toneMapOptions: ToneMappingContext) {
    super();
    if (defaultCamera === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "RayCaster::constructor", "Default camera not set");
    }

    if (inScreen === null) {
      this.screenBuffer = new ScreenBuffer(null, defaultCamera, toneMapOptions);
      this.doDeleteScreen = true;
    }
    else {
      this.screenBuffer = inScreen;
      this.screenBuffer.setToneMappingContext(toneMapOptions);
      this.doDeleteScreen = true;
    }
  }

  public override defaults(): void {
  }

  public override getName(): string {
    return RayCaster.NAME;
  }

  public override initialize(lightPatches: ArrayList<Patch>): void {
    void lightPatches;
  }

  public override execute(
    ip: ImageOutputTarget | null,
    scene: Scene,
    radianceMethod: RadianceMethod,
    toneMapOptions: ToneMappingContext,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): void {
    if (RayCaster.rayCaster !== null) {
      RayCaster.rayCaster = null;
    }
    RayCaster.rayCaster = new RayCaster(null, scene.camera, toneMapOptions);
    RayCaster.rayCaster.render(scene, radianceMethod, toneMapOptions, renderOptions, epsilon);
    if (RayCaster.rayCaster !== null && ip !== null) {
      RayCaster.rayCaster.save(ip);
    }
  }

  public override saveImage(imageOutputTarget: ImageOutputTarget): boolean {
    if (RayCaster.rayCaster === null) {
      return false;
    }

    RayCaster.rayCaster.save(imageOutputTarget);
    return true;
  }

  public override terminate(): void {
    RayCaster.rayCaster = null;
  }

  private static clipUv(numberOfVertices: number, u: number[], v: number[], epsilon: number): void {
    if (u[0]! > 1.0 - epsilon) {
      u[0] = 1.0 - epsilon;
    }
    if (v[0]! > 1.0 - epsilon) {
      v[0] = 1.0 - epsilon;
    }
    if (numberOfVertices === 3 && (u[0]! + v[0]!) > 1.0 - epsilon) {
      if (u[0]! > v[0]!) {
        u[0] = 1.0 - v[0]! - epsilon;
      }
      else {
        v[0] = 1.0 - u[0]! - epsilon;
      }
    }
    if (u[0]! < epsilon) {
      u[0] = epsilon;
    }
    if (v[0]! < epsilon) {
      v[0] = epsilon;
    }
  }

  /**
  Determines the radiance of the nearest patch visible through the pixel
  (x,y). P shall be the nearest patch visible in the pixel.
  */
  private getRadianceAtPixel(
    camera: Camera,
    x: number,
    y: number,
    patch: Patch,
    radianceMethod: RadianceMethod | null,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): ColorRgbMutable {
    const radiance = new ColorRgbMutable();
    radiance.clear();

    if (radianceMethod !== null) {
      // Ray pointing from the eye through the center of the pixel.
      let ray = new Ray();
      ray = ray.withOrigin(camera.eyePosition);
      ray = ray.withDirection(this.screenBuffer.getPixelVector(x, y));
      ray = ray.withDirection(ray.getDirection().normalized(epsilon));

      // Find intersection point of ray with patch
      let point = new Vector3Dd();
      let dist = patch.getNormal().dotProduct(ray.getDirection());
      dist = -(patch.getNormal().dotProduct(ray.getOrigin()) + patch.getPlaneConstant()) / dist;
      point = ray.getOrigin().add(ray.getDirection().multiply(dist));

      // Find surface coordinates of hit point on patch
      const u = [0.0];
      const v = [0.0];
      patch.uv(point, u, v);

      // Boundary check is necessary because Z-buffer algorithm does
      // not yield exactly the same result as ray tracing at patch boundaries.
      RayCaster.clipUv(patch.numberOfVertices, u, v, epsilon);

      // Reverse ray direction and get radiance emitted at hit point towards the eye
      const dir = new Vector3Dd(-ray.getDirection().x(), -ray.getDirection().y(), -ray.getDirection().z());
      return radianceMethod.getRadiance(camera, patch, u[0]!, v[0]!, dir, renderOptions, epsilon);
    }
    return radiance;
  }

  public render(
    scene: Scene,
    radianceMethod: RadianceMethod | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): void {
    if (scene.camera === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "RayCaster::render", "Scene camera not set");
      return;
    }

    this.screenBuffer.setToneMappingContext(toneMapOptions);
    const t = process.hrtime.bigint();

    const idRenderer = new SoftIdsWrapper(scene, renderOptions, epsilon);

    const width = [0];
    const height = [0];
    idRenderer.getSize(width, height);
    if (width[0]! !== this.screenBuffer.getHRes() || height[0]! !== this.screenBuffer.getVRes()) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "RayCaster::render", "ID buffer size doesn't match screen size");
    }

    // This is the main loop for ray-casting
    for (let y = 0; y < height[0]!; y++) {
      for (let x = 0; x < width[0]!; x++) {
        const patch = idRenderer.getPatchAtPixel(x, y);
        if (patch !== null) {
          const rad = this.getRadianceAtPixel(scene.camera, x, y, patch, radianceMethod, renderOptions, epsilon);
          this.screenBuffer.add(x, y, rad);
        }
      }

      this.screenBuffer.renderScanline(y);
    }

    Statistics.instance().rayTracer.totalTime = Number(process.hrtime.bigint() - t) / 1_000_000_000.0;
    Statistics.instance().rayTracer.rayCount = 0;
    Statistics.instance().rayTracer.pixelCount = 0;
  }

  public display(): void {
    this.screenBuffer.render();
  }

  public save(ip: ImageOutputTarget): void {
    this.screenBuffer.writeFile(ip);
  }
}
