import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { SoftIds } from "../../render/SoftIds";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { ToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { SCREEN_ITERATE_CALLBACK } from "./SCREEN_ITERATE_CALLBACK";
import { ScreenIterateState } from "./ScreenIterateState";

export class ScreenIterate {
  private static state = new ScreenIterateState();

  private static wakeUpRender(): number {
    return 1 << 1;
  }

  private static updateCpuSecs(): void {
    const now = process.hrtime.bigint();
    ScreenIterate.state.cpuSeconds += Number(now - ScreenIterate.state.lastTime) / 1_000_000_000.0;
    ScreenIterate.state.lastTime = now;
  }

  private static init(): void {
    ScreenIterate.state.wakeUp = 0;
    // initialize the timer
    ScreenIterate.state.lastTime = process.hrtime.bigint();
    ScreenIterate.state.cpuSeconds = 0.0;
    ScreenIterate.state.pixelCount = 0;
  }

  private static finish(): void {
    ScreenIterate.updateCpuSecs();
  }

  public static sequential<T>(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    callback: SCREEN_ITERATE_CALLBACK<T>,
    data: T,
    toneMapOptions: ToneMappingContext
  ): void {
    ScreenIterate.init();

    const width = globalThis.Math.trunc(camera.getViewportXSize());
    const height = globalThis.Math.trunc(camera.getViewportYSize());
    const rgb = new Array<ColorRgbMutable>(width);
    for (let i = 0; i < width; i++) {
      rgb[i] = new ColorRgbMutable();
    }

    for (let i = 0; i < height; i++) {
      for (let j = 0; j < width; j++) {
        const col = callback(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, j, i, data);
        rgb[j]!.setFromImmutable(ToneMap.radianceToRgb(col.toImmutable(), toneMapOptions));
        ScreenIterate.state.pixelCount++;
      }

      SoftIds.softRenderPixels(width, 1, rgb, toneMapOptions);
    }

    ScreenIterate.finish();
  }

  private static fillRect(
    camera: CameraRaySampler,
    x0: number,
    y0: number,
    x1: number,
    y1: number,
    col: ColorRgbMutable,
    rgb: ColorRgbMutable[]
  ): void {
    for (let x = x0; x < x1; x++) {
      for (let y = y0; y < y1; y++) {
        const c = rgb[y * globalThis.Math.trunc(camera.getViewportXSize()) + x];
        c!.set(col.getRed(), col.getGreen(), col.getBlue());
      }
    }
  }

  private static renderSegment(
    width: number,
    yMin: number,
    yMax: number,
    rgb: ColorRgbMutable[],
    toneMapOptions: ToneMappingContext
  ): void {
    const height = yMax - yMin;
    if (height <= 0) {
      return;
    }
    const segment = new Array<ColorRgbMutable>(width * height);
    const srcOffset = yMin * width;
    for (let i = 0; i < segment.length; i++) {
      const src = rgb[srcOffset + i];
      segment[i] = new ColorRgbMutable(src!.getRed(), src!.getGreen(), src!.getBlue());
    }
    SoftIds.softRenderPixels(width, height, segment, toneMapOptions);
  }

  public static progressive<T>(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    callback: SCREEN_ITERATE_CALLBACK<T>,
    data: T,
    toneMapOptions: ToneMappingContext
  ): void {
    let x0: number;
    let y0: number;
    let x1: number;
    let y1: number;
    let stepSize: number;
    let xSteps: number;
    let ySteps: number;
    let xStepDone: boolean;
    let yStepDone: boolean;
    let skip: boolean;
    let yMin: number;
    let yMax: number;

    ScreenIterate.init();

    const width = globalThis.Math.trunc(camera.getViewportXSize());
    const height = globalThis.Math.trunc(camera.getViewportYSize());
    const pixelRGB = new ColorRgbMutable();
    const rgb = new Array<ColorRgbMutable>(width * height);

    const white = new ColorRgbMutable(1.0, 1.0, 1.0);

    for (let i = 0; i < width * height; i++) {
      rgb[i] = new ColorRgbMutable(white.getRed(), white.getGreen(), white.getBlue());
    }

    stepSize = 64;
    skip = false;
    yMin = height + 1;
    yMax = -1;

    while (stepSize > 0) {
      y0 = 0;
      ySteps = 0;
      yStepDone = false;

      while (!yStepDone) {
        y1 = y0 + stepSize;
        if (y1 >= height) {
          y1 = height;
          yStepDone = true;
        }

        yMin = globalThis.Math.min(y0, yMin);
        yMax = globalThis.Math.max(y1, yMax);

        x0 = 0;
        xSteps = 0;
        xStepDone = false;

        while (!xStepDone) {
          x1 = x0 + stepSize;

          if (x1 >= width) {
            x1 = width;
            xStepDone = true;
          }

          if (!skip || ((ySteps & 1) !== 0) || ((xSteps & 1) !== 0)) {
            const col = callback(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, x0, height - y0 - 1, data);
            pixelRGB.setFromImmutable(ToneMap.radianceToRgb(col.toImmutable(), toneMapOptions));
            ScreenIterate.fillRect(camera, x0, y0, x1, y1, pixelRGB, rgb);

            ScreenIterate.state.pixelCount++;

            if ((ScreenIterate.state.wakeUp & ScreenIterate.wakeUpRender()) !== 0) {
              ScreenIterate.state.wakeUp = ScreenIterate.state.wakeUp & (~ScreenIterate.wakeUpRender());
              if (yMax > 0 && yMax > yMin) {
                ScreenIterate.renderSegment(width, yMin, yMax, rgb, toneMapOptions);
              }
              yMin = globalThis.Math.max(0, yMax - stepSize);
            }
          }

          x0 = x1;
          xSteps++;
        }

        if (yMax >= height) {
          if (yMax > yMin) {
            ScreenIterate.renderSegment(width, yMin, yMax, rgb, toneMapOptions);
          }
          yMax = -1;
        }

        y0 = y1;
        ySteps++;
      }

      skip = true;
      stepSize = globalThis.Math.trunc(stepSize / 2);
    }

    ScreenIterate.finish();
  }
}
