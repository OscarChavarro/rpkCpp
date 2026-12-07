import { String as JavaString } from "vitral/dist/java/lang/String";
import { OutputStream } from "vitral/dist/java/io/OutputStream";
import { System } from "rpk-base/dist/java/lang/System";
import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { OptionsGroupRaytracing } from "./options/OptionsGroupRaytracing";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { RpkConfiguration } from "rpk-base/dist/vsdk/toolkit/options/RpkConfiguration";
import { ImageOutputTarget } from "rpk-base/dist/vsdk/toolkit/render/ImageOutputTarget";
import { BidirectionalPathRaytracer } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracer";
import { BidirectionalPathTracingState } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState";
import { LightList } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList";
import { RayTracer } from "rpk-base/dist/vsdk/toolkit/raycasting/common/RayTracer";
import { RayCaster } from "rpk-base/dist/vsdk/toolkit/raycasting/simple/RayCaster";
import { RayMatter } from "rpk-base/dist/vsdk/toolkit/raycasting/simple/RayMatter";
import { RayMatterState } from "rpk-base/dist/vsdk/toolkit/raycasting/simple/RayMatterState";
import { StochasticRaytracer } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracer";
import { StochasticRayTracingState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState";
import { Canvas } from "rpk-base/dist/vsdk/toolkit/render/Canvas";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { CameraRaySampler } from "vitral/dist/vsdk/toolkit/environment/camera/CameraRaySampler";
import { Patch } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Patch";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";

export class Raytrace {
  private constructor() {
  }

  private static toArrayList(input: Patch[] | null): ArrayList<Patch> {
    const out = new ArrayList<Patch>();
    for (let i = 0; input !== null && i < input.length; i++) {
      out.add(input[i]!);
    }
    return out;
  }

  /**
  This routine sets the current raytracing method to be used
  */
  private static rayTraceSetMethod(
    rayTracer: RayTracer | null,
    lightSourcePatches: Patch[] | null,
    lightList: Array<LightList | null> | null
  ): void {
    if (lightList !== null) {
      // Parameter intentionally unused in C++ implementation.
    }
    if (rayTracer !== null) {
      rayTracer.initialize(Raytrace.toArrayList(lightSourcePatches));
    }
  }

  private static rayTraceCreateRayTracerFromName(
    rayTracerName: string,
    scene: Scene,
    toneMapOptions: ToneMappingContext,
    rayMatterState: RayMatterState,
    bidirectionalPathState: BidirectionalPathTracingState,
    stochasticRayTracingState: StochasticRayTracingState,
    lightList: Array<LightList | null> | null
  ): RayTracer | null {
    let newRaytracer: RayTracer | null;
    const raySampler = scene.camera === null ? null : new CameraRaySampler(scene.camera);
    if (rayTracerName === "RayMatting") {
      newRaytracer = new RayMatter(null, raySampler, rayMatterState, toneMapOptions);
    }
    else if (rayTracerName === "RayCasting") {
      newRaytracer = new RayCaster(null, raySampler, toneMapOptions);
    }
    else if (rayTracerName === "BidirectionalPathTracing") {
      newRaytracer = new BidirectionalPathRaytracer(bidirectionalPathState, lightList === null ? null : lightList[0]!);
    }
    else if (rayTracerName === "StochasticRaytracing") {
      newRaytracer = new StochasticRaytracer(lightList === null ? null : lightList[0]!, stochasticRayTracingState);
    }
    else {
      newRaytracer = null;
    }

    Raytrace.rayTraceSetMethod(newRaytracer, scene.lightSourcePatchList, lightList);

    if (newRaytracer === null && (rayTracerName === null || rayTracerName.substring(0, 4).toLowerCase() !== "none")) {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "", JavaString.format("Invalid raytracing method name '%s'", rayTracerName).toString());
    }

    return newRaytracer;
  }

  public static rayTraceCreate(
    scene: Scene,
    toneMapOptions: ToneMappingContext,
    rayTracerName: string,
    rayMatterState: RayMatterState,
    bidirectionalPathState: BidirectionalPathTracingState,
    stochasticRayTracingState: StochasticRayTracingState,
    lightList: Array<LightList | null> | null
  ): RayTracer | null {
    const rayTracer = Raytrace.rayTraceCreateRayTracerFromName(
      rayTracerName,
      scene,
      toneMapOptions,
      rayMatterState,
      bidirectionalPathState,
      stochasticRayTracingState,
      lightList
    );

    if (rayTracer !== null) {
      rayTracer.defaults();
    }
    return rayTracer;
  }

  public static rayTraceSaveImage(
    fileName: string,
    stream: OutputStream | null,
    isPipe: number,
    scene: Scene,
    rayTracer: RayTracer | null
  ): void {
    if (stream === null) {
      return;
    }
    if (scene.camera === null) {
      return;
    }

    const t = process.hrtime.bigint();

    const img = ImageOutputTarget.create(fileName, stream, isPipe);
    if (img === null) {
      return;
    }

    if (rayTracer === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "", "No ray tracing method active");
    }
    else if (!rayTracer.saveImage(img)) {
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "", JavaString.format("No previous %s image available", rayTracer.getName()).toString());
    }

    System.out.printf(
      "Raytrace save image: %g secs.\n",
      Number(process.hrtime.bigint() - t) / 1_000_000_000.0
    );
  }

  public static rayTraceParseOptions(argc: number[], argv: string[], rayTracerName: string[]): void {
    OptionsGroupRaytracing.parse(argc, argv, rayTracerName);
  }

  public static rayTraceExecute(
    fileName: string | null,
    stream: OutputStream | null,
    isPipe: number,
    scene: Scene,
    radianceMethod: RadianceMethod,
    rayTracer: RayTracer | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RpkConfiguration,
    epsilon: number
  ): void {
    renderOptions.setRenderRayTracedImage(true);
    scene.acceptCameraChange();

    Canvas.canvasPushMode();
    RayTracer.rayTrace(
      fileName ?? "",
      stream,
      isPipe,
      rayTracer,
      scene,
      radianceMethod,
      toneMapOptions,
      renderOptions.isSmoothShading(),
      renderOptions.isBackfaceCulling(),
      epsilon
    );
    Canvas.canvasPullMode();
  }
}
