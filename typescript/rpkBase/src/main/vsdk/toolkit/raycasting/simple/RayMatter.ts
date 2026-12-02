/**
Original version by Vincent Masselus adapted by Pieter Peers (2001-06-01)
*/

import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { RendererConfiguration } from "../../material/RendererConfiguration";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "vitral/dist/vsdk/toolkit/environment/geometry/element/Ray";
import { Statistics } from "../../common/statistics/Statistics";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import { BoxFilter } from "../common/BoxFilter";
import { NormalFilter } from "../common/NormalFilter";
import { PixelFilter } from "../common/PixelFilter";
import { RayTools } from "../common/RayTools";
import { Random48 } from "../../common/Random48";
import { RayTracer } from "../common/RayTracer";
import { TentFilter } from "../common/TentFilter";
import { ScreenBuffer } from "../../render/ScreenBuffer";
import { Camera } from "../../scene/Camera";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { Scene } from "../../scene/Scene";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { RayMatterFilterType } from "./RayMatterFilterType";
import { RayMatterState } from "./RayMatterState";

export class RayMatter extends RayTracer {
  private static rayMatter: RayMatter | null = null;
  private static readonly NAME = "Ray Matting";
  private screenBuffer: ScreenBuffer;
  private pixelFilter: PixelFilter | null;
  private doDeleteScreen: boolean;
  private rayMatterState: RayMatterState;

  public constructor(
    screen: ScreenBuffer | null,
    camera: Camera | null,
    inRayMatterState: RayMatterState,
    toneMapOptions: ToneMappingContext
  ) {
    super();
    this.rayMatterState = inRayMatterState;

    if (screen === null) {
      this.screenBuffer = new ScreenBuffer(null, camera, toneMapOptions);
      this.doDeleteScreen = false;
    }
    else {
      this.screenBuffer = screen;
      this.screenBuffer.setToneMappingContext(toneMapOptions);
      this.doDeleteScreen = false;
    }

    this.pixelFilter = null;
    this.screenBuffer.setRgbImage(true);
  }

  public override defaults(): void {
    // Defaults are owned by the caller-provided RayMatterState instance.
  }

  public override getName(): string {
    return RayMatter.NAME;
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
    void radianceMethod;
    void renderOptions;

    if (RayMatter.rayMatter !== null) {
      RayMatter.rayMatter = null;
    }
    RayMatter.rayMatter = new RayMatter(
      null,
      scene.camera,
      this.rayMatterState,
      toneMapOptions
    );
    RayMatter.rayMatter.doMatting(scene.camera, scene.getSceneQuery(), scene.getSceneQueryWorkspace(), epsilon);
    if (ip !== null && RayMatter.rayMatter !== null) {
      RayMatter.rayMatter.save(ip);
    }
  }

  public override saveImage(imageOutputTarget: ImageOutputTarget): boolean {
    if (RayMatter.rayMatter === null) {
      return false;
    }

    RayMatter.rayMatter.save(imageOutputTarget);
    return true;
  }

  public override terminate(): void {
    RayMatter.rayMatter = null;
  }

  public createFilter(): void {
    if (this.pixelFilter !== null) {
      this.pixelFilter = null;
    }

    if (this.rayMatterState.filter === RayMatterFilterType.BOX_FILTER) {
      this.pixelFilter = new BoxFilter();
    }
    if (this.rayMatterState.filter === RayMatterFilterType.TENT_FILTER) {
      this.pixelFilter = new TentFilter();
    }
    if (this.rayMatterState.filter === RayMatterFilterType.GAUSS_FILTER) {
      this.pixelFilter = new NormalFilter();
    }
    if (this.rayMatterState.filter === RayMatterFilterType.GAUSS2_FILTER) {
      this.pixelFilter = new NormalFilter(0.5, 1.5);
    }
  }

  public doMatting(camera: Camera | null, sceneQuery: SceneQuery | null, sceneWorldSceneQueryWorkspace: SceneQueryWorkspace | null, epsilon: number): void {
    if (camera === null || sceneQuery === null || sceneWorldSceneQueryWorkspace === null) {
      return;
    }

    const t = process.hrtime.bigint();
    // Fixed erand48 state, as the C++ port: reproducible runs
    const rayMatterRngState = [0x1234, 0x5678, 0x9abc];

    this.createFilter();

    // Main loop for ray matter
    for (let y = 0; y < camera.ySize; y++) {
      for (let x = 0; x < camera.xSize; x++) {
        let hits = 0.0;

        for (let i = 0; i < this.rayMatterState.samplesPerPixel; i++) {
          // Uniform random var
          const dx = [Random48.erand48(rayMatterRngState)];
          const dy = [Random48.erand48(rayMatterRngState)];

          // Insert non-uniform sampling here
          if (this.pixelFilter !== null) {
            this.pixelFilter.sample(dx, dy);
          }

          // Generate ray
          let ray = new Ray();
          ray = ray.withOrigin(camera.eyePosition);
          ray = ray.withDirection(this.screenBuffer.getPixelVector(x, y, dx[0] ?? 0.0, dy[0] ?? 0.0));
          ray = ray.withDirection(ray.getDirection().normalized(epsilon));

          // Check if hit
          if (RayTools.findRayIntersection(sceneQuery, sceneWorldSceneQueryWorkspace, ray, null, null, null, epsilon) !== null) {
            hits++;
          }
        }

        // Add matte value to screen buffer
        let value = hits / this.rayMatterState.samplesPerPixel;
        if (value > 1.0) {
          value = 1.0;
        }

        const matte = new ColorRgbMutable();
        matte.set(value, value, value);
        this.screenBuffer.add(x, y, matte);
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
