import { RenderRayStatistics } from "@vitral/base/vsdk/toolkit/mathCore/statistics/RenderRayStatistics";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { StratifiedSampling2D } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D";
import { SplitMix64Sequence } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { ScreenBuffer } from "../../scene/builder/ScreenBuffer";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { RadianceMethodAlgorithm } from "../../scene/RadianceMethodAlgorithm";
import { Scene } from "../../scene/Scene";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { LightList } from "../bidirectionalRaytracing/LightList";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { RayTools } from "../common/RayTools";
import { RayTracer } from "../common/RayTracer";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { PhotonMapRadianceMethod } from "../photonMap/PhotonMapRadianceMethod";
import { NextEventSampler } from "../raytracing/NextEventSampler";
import { PixelSampler } from "../raytracing/PixelSampler";
import { RandomWalkFinalTracingWorkers } from "./RandomWalkFinalTracingWorkers";
import { SampleConnectionFlags } from "../raytracing/SampleConnectionFlags";
import { SamplerConfig } from "../raytracing/SamplerConfig";
import { ScreenIterate } from "../raytracing/ScreenIterate";
import { RayTracingLightMode } from "./RayTracingLightMode";
import { RayTracingRadMode } from "./RayTracingRadMode";
import { RayTracingSamplingMode } from "./RayTracingSamplingMode";
import { ScatterInfo } from "./ScatterInfo";
import { StochasticRayTracingState } from "./StochasticRayTracingState";
import { StochasticRaytracerCallbackData } from "./StochasticRaytracerCallbackData";
import { StochasticRaytracingConfiguration } from "./StochasticRaytracingConfiguration";
import { StorageReadout } from "./StorageReadout";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { MultipleImportanceSampling } from "@vitral/base/vsdk/toolkit/render/sampling/MultipleImportanceSampling";

export class StochasticRaytracer extends RayTracer {
  private static readonly PHOTON_MAP_MIN_DIST = 0.02;
  private static readonly PHOTON_MAP_MIN_DIST2 = StochasticRaytracer.PHOTON_MAP_MIN_DIST * StochasticRaytracer.PHOTON_MAP_MIN_DIST;
  private static override name = "Stochastic Raytracing & Final Gathers";
  private lightList: LightList | null;
  private rayTracingState: StochasticRayTracingState;

  public constructor(inLightList: LightList | null, inRayTracingState: StochasticRayTracingState) {
    super();
    this.lightList = inLightList;
    this.rayTracingState = inRayTracingState;
  }

  public override defaults(): void {
    // Defaults are owned by the caller-provided StochasticRayTracingState instance.
  }

  public override getName(): string {
    return StochasticRaytracer.name;
  }

  public override initialize(lightPatches: ArrayList<Patch>): void {
    void lightPatches;
  }

  private static toArrayList(scenePatches: Patch[] | null): ArrayList<Patch> {
    const out = new ArrayList<Patch>();
    for (let i = 0; scenePatches !== null && i < scenePatches.length; i++) {
      out.add(scenePatches[i]!);
    }
    return out;
  }

  /**
Raytrace the current scene as seen with the current camera.
*/
  public override execute(
    ip: ImageOutputTarget | null,
    scene: Scene,
    radianceMethod: RadianceMethod,
    toneMapOptions: ToneMappingContext,
    smoothShading: boolean,
    backfaceCulling: boolean,
    epsilon: number
  ): void {
    void backfaceCulling;

    if (toneMapOptions === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "StochasticRaytracer::execute", "Tone mapping context not provided");
    }

    const raySampler = new CameraRaySampler(scene.camera!);
    const config = new StochasticRaytracingConfiguration(
      raySampler,
      this.rayTracingState,
      StochasticRaytracer.toArrayList(scene.lightSourcePatchList),
      radianceMethod,
      toneMapOptions,
      this.lightList
    );
    const callbackData = new StochasticRaytracerCallbackData(config, radianceMethod, smoothShading);

    if (this.rayTracingState.doFrameCoherent !== 0) {
      StochasticRaytracer.srand48(this.rayTracingState.baseSeed);
    }

    const parallelRequested = radianceMethod !== null && radianceMethod.className === RadianceMethodAlgorithm.RANDOM_WALK
      && this.rayTracingState.randomWalkFinalThreads > 1;
    const parallelSupported = this.rayTracingState.radMode === RayTracingRadMode.STORED_NONE
      && this.rayTracingState.reflectionSampling === RayTracingSamplingMode.BRDF_SAMPLING
      && this.rayTracingState.doFrameCoherent === 0 && this.rayTracingState.doCorrelatedSampling === 0;
    if (parallelRequested && !parallelSupported) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "execute",
        "Random Walk parallel final tracing requires BRDF sampling without stored radiance, "
        + "or coherent or correlated sampling; tracing serially");
    }

    if (parallelRequested && parallelSupported) {
      this.traceRandomWalkInParallel(scene, raySampler, config, callbackData, epsilon);
    }
    else if (this.rayTracingState.progressiveTracing === 0) {
      ScreenIterate.sequential(
        raySampler,
        scene.getSceneQuery() as SceneQuery,
        scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
        scene.background,
        StochasticRaytracer.calcPixel,
        callbackData,
        toneMapOptions
      );
    }
    else {
      ScreenIterate.progressive(
        raySampler,
        scene.getSceneQuery() as SceneQuery,
        scene.getSceneQueryWorkspace() as SceneQueryWorkspace,
        scene.background,
        StochasticRaytracer.calcPixel,
        callbackData,
        toneMapOptions
      );
    }

    config.screen!.render();

    if (ip !== null) {
      config.screen!.writeFile(ip);
    }

    this.rayTracingState.lastScreen = config.screen;
    config.screen = null;
    this.lightList = config.rayTracingLightList;
    config.release();
  }

  /**
  Parallel final tracing after Random Walk (C++ traceRandomWalkInParallel):
  worker i traces the rows i, i + workers, ... and each pixel takes its
  samples from its own sequence (see SplitMix64Sequence), so the image does not
  depend on the scheduling of the workers. Only the main thread touches the
  screen.

  TypeScript adaptation: the workers are threads over the shared scene input
  (see RandomWalkFinalTracingWorkers), which do not run the Random Walk
  solve; each one writes its ray count and its pixels, in the order it traced
  them, to its record in shared memory. The main thread is worker 0
  */
  private traceRandomWalkInParallel(
    scene: Scene,
    raySampler: CameraRaySampler,
    config: StochasticRaytracingConfiguration,
    callbackData: StochasticRaytracerCallbackData,
    epsilon: number
  ): void {
    const width = globalThis.Math.trunc(raySampler.getViewportXSize());
    const height = globalThis.Math.trunc(raySampler.getViewportYSize());
    const requested = this.rayTracingState.randomWalkFinalThreads < height
      ? this.rayTracingState.randomWalkFinalThreads : height;
    const stats = this.rayTracingState.rayStatistics;
    stats.clear();

    const tracing = RandomWalkFinalTracingWorkers.start(requested, scene, this.rayTracingState,
      callbackData.smoothShading, epsilon);
    const workers = tracing.getNumberOfWorkers();
    process.stderr.write(`Tracing Random Walk final image with ${workers} workers\n`);

    // As a C++ worker's configuration, which has no screen: the pixels go to
    // the screen only after all the workers end
    const screen = config.screen;
    config.screen = null;
    StochasticRaytracer.traceRows(scene, raySampler, config, callbackData, 0, workers, tracing.getRecord(0));
    config.screen = screen;
    tracing.finish();

    // The ray counts of the threads, as RenderRayStatistics.exportCounters
    // gives them (rays first)
    const counters = new Float64Array(6);
    for (let w = 0; w < workers; w++) {
      counters[0] = tracing.getRecord(w)[0]!;
      stats.addCounters(counters);
    }
    const color = new ColorRgbMutable();
    for (let y = 0; y < height; y++) {
      const values = tracing.getRecord(y % workers);
      let index = 1 + 3 * Math.floor(y / workers) * width;
      for (let x = 0; x < width; x++) {
        color.set(values[index]!, values[index + 1]!, values[index + 2]!);
        index += 3;
        config.screen!.add(x, y, color);
      }
    }
  }

  /**
  The rows of a worker of the parallel Random Walk final tracing (C++
  FinalTraceWorker::run), in the main thread or in a worker: writes to
  record its pixels, in the order it traces them, after the ray count of
  this thread, which it writes last
  @param raySampler the camera's ray sampler: the main thread's, or in a
  worker the one rebuilt bit for bit from its values (as a C++ worker builds
  its own from the scene's camera)
  */
  public static traceRows(
    scene: Scene,
    raySampler: CameraRaySampler,
    config: StochasticRaytracingConfiguration,
    callbackData: StochasticRaytracerCallbackData,
    worker: number,
    workers: number,
    record: Float64Array
  ): void {
    const width = globalThis.Math.trunc(raySampler.getViewportXSize());
    const height = globalThis.Math.trunc(raySampler.getViewportYSize());
    const sceneQuery = scene.getSceneQuery() as SceneQuery;
    const workspace = scene.getSceneQueryWorkspace() as SceneQueryWorkspace;
    const rayStatistics = new RenderRayStatistics();
    const previousStatistics = workspace.getRayStatistics();
    workspace.setRayStatistics(rayStatistics);
    const sampleSequence = new SplitMix64Sequence();
    config.sampleSequence = sampleSequence;
    let position = 1;
    for (let y = worker; y < height; y += workers) {
      for (let x = 0; x < width; x++) {
        sampleSequence.startSequence(((y * width + x) ^ config.baseSeed) >>> 0);
        const pixel = StochasticRaytracer.calcPixel(raySampler, sceneQuery, workspace, scene.background, x, y, callbackData);
        record[position++] = pixel.getRed();
        record[position++] = pixel.getGreen();
        record[position++] = pixel.getBlue();
      }
    }
    config.sampleSequence = null;
    workspace.setRayStatistics(previousStatistics);
    record[0] = rayStatistics.getRays();
  }

  public override saveImage(imageOutputTarget: ImageOutputTarget): boolean {
    if (imageOutputTarget !== null && this.rayTracingState.lastScreen !== null) {
      this.rayTracingState.lastScreen.sync();
      this.rayTracingState.lastScreen.writeFile(imageOutputTarget);
      return true;
    }
    else {
      return false;
    }
  }

  public override terminate(): void {
    this.rayTracingState.lastScreen = null;
    this.lightList = null;
  }

  private static stochasticRaytracerGetScatteredRadiance(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    thisNode: SimpleRaytracingPathNode,
    config: StochasticRaytracingConfiguration,
    readout: StorageReadout,
    radianceMethod: RadianceMethod | null,
    smoothShading: boolean,
    epsilon: number
  ): ColorRgbMutable {
    let siCurrent: number;
    let si: ScatterInfo;

    const newNode = new SimpleRaytracingPathNode();
    thisNode.attach(newNode);

    const result = new ColorRgbMutable();
    result.clear();

    if ((config.samplerConfig.surfaceSampler === null) ||
      (thisNode.getDepth() >= config.samplerConfig.maxDepth)) {
      return result;
    }

    if ((config.siStorage.flags !== 0) &&
      (readout === StorageReadout.SCATTER)) {
      si = config.siStorage;
      siCurrent = -1;
    }
    else {
      si = config.siOthers[0]!;
      siCurrent = 0;
    }

    while (siCurrent < config.siOthersCount) {
      let numberOfSamples: number;

      if (si.DoneSomePreviousBounce(thisNode)) {
        numberOfSamples = si.nrSamplesAfter;
      }
      else {
        numberOfSamples = si.nrSamplesBefore;
      }

      if (numberOfSamples > 2) {
        let albedo = new ColorRgbMutable();
        albedo.clear();
        if (thisNode.useBsdf !== null) {
          const shadingPointOk = [false];
          thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
          if (shadingPointOk[0]) {
            albedo = new ColorRgbMutable(thisNode.useBsdf.scatteredPower(si.flags, null));
          }
          else {
            albedo = new ColorRgbMutable(0.0, 0.0, 0.0);
          }
        }
        if (albedo.average() < epsilon) {
          numberOfSamples = 0;
        }
      }

      if ((numberOfSamples > 0) && (thisNode.getDepth() + 1 < config.samplerConfig.maxDepth)) {
        const x1 = [0.0];
        const x2 = [0.0];
        let factor: number;
        const stratified = new StratifiedSampling2D(numberOfSamples);
        let radiance: ColorRgbMutable;
        const doRR = thisNode.getDepth() >= config.samplerConfig.minDepth;

        for (let i = 0; i < numberOfSamples; i++) {
          stratified.sample(x1, x2, config.sampleSequence);

          if (
            config.samplerConfig.surfaceSampler!.sample(
              camera,
              sceneQuery,
              sceneSceneQueryWorkspace,
              sceneBackground,
              thisNode.previous(),
              thisNode,
              newNode,
              x1[0]!,
              x2[0]!,
              epsilon,
              doRR,
              si.flags
            )
            && ((newNode.getRayType() !== PathRayType.ENVIRONMENT) || (config.backgroundIndirect))
          ) {
            if (newNode.getRayType() !== PathRayType.ENVIRONMENT) {
              newNode.assignBsdfAndNormal();
            }

            if (config.doFrameCoherent !== 0 || config.doCorrelatedSampling !== 0) {
              config.seedConfig.save(newNode.getDepth());
            }

            if (siCurrent === -1) {
              radiance = StochasticRaytracer.stochasticRaytracerGetRadiance(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                newNode,
                config,
                StorageReadout.READ_NOW,
                numberOfSamples,
                radianceMethod,
                smoothShading, epsilon
              );
            }
            else {
              radiance = StochasticRaytracer.stochasticRaytracerGetRadiance(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                newNode,
                config,
                readout,
                numberOfSamples,
                radianceMethod,
                smoothShading, epsilon
              );
            }

            if (config.doFrameCoherent !== 0 || config.doCorrelatedSampling !== 0) {
              config.seedConfig.Restore(newNode.getDepth());
            }

            factor = newNode.getGeometricFactor() / (newNode.getPdfFromPrev() * numberOfSamples);

            radiance.scalarProductScaled(radiance, factor, thisNode.getBsdfEval());
            result.add(radiance, result);
          }
        }
      }

      siCurrent++;
      if (siCurrent < config.siOthersCount) {
        si = config.siOthers[siCurrent]!;
      }
    }

    thisNode.setNext(null);
    return result;
  }

  private static srGetDirectRadiance(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    prevNode: SimpleRaytracingPathNode,
    config: StochasticRaytracingConfiguration,
    readout: StorageReadout,
    epsilon: number
  ): ColorRgbMutable {
    const result = new ColorRgbMutable();
    const radiance = new ColorRgbMutable();
    result.clear();
    const dirEL = new Vector3Dd();

    if (readout === StorageReadout.READ_NOW && config.radMode === RayTracingRadMode.STORED_PHOTON_MAP) {
      return result;
    }

    const nes = config.samplerConfig.neSampler as NextEventSampler;

    if ((nes !== null) &&
      (config.nextEventSamples > 0) &&
      (prevNode.getDepth() + 1 < config.samplerConfig.maxDepth)) {
      const lightNode = new SimpleRaytracingPathNode();
      const x1 = [0.0];
      const x2 = [0.0];
      let geom: number;
      let weight: number;
      let cl: number;
      let cr: number;
      let factor: number;
      let nrs: number;
      let lightsToDo = true;

      if (config.lightMode === RayTracingLightMode.ALL_LIGHTS) {
        lightsToDo = nes.ActivateFirstUnit();
      }

      while (lightsToDo) {
        const stratified = new StratifiedSampling2D(config.nextEventSamples);

        for (let i = 0; i < config.nextEventSamples; i++) {
          stratified.sample(x1, x2, config.sampleSequence);

          if (
            config.samplerConfig.neSampler!.sample(
              camera,
              sceneQuery,
              sceneSceneQueryWorkspace,
              sceneBackground,
              prevNode.previous(),
              prevNode,
              lightNode,
              x1[0]!,
              x2[0]!,
              epsilon,
              true,
              ScatteringComponent.SCATTERING_ALL
            )
            && (RayTools.pathNodesVisible(sceneQuery, sceneSceneQueryWorkspace, prevNode, lightNode, epsilon))
          ) {
            let siCurrent: number;
            let si: ScatterInfo;

            if ((config.siStorage.flags !== 0) && (readout === StorageReadout.SCATTER)) {
              si = config.siStorage;
              siCurrent = -1;
            }
            else {
              si = config.siOthers[0]!;
              siCurrent = 0;
            }

            while (siCurrent < config.siOthersCount) {
              let doSi = true;

              if (((config.reflectionSampling === RayTracingSamplingMode.PHOTON_MAP_SAMPLING)
                || (config.reflectionSampling === RayTracingSamplingMode.CLASSICAL_SAMPLING))
                && ((si.flags & ScatteringComponent.SCATTERING_SPECULAR) !== 0)) {
                doSi = false;
              }

              if (doSi) {
                geom = SamplerConfig.pathNodeConnect(
                  camera,
                  prevNode,
                  lightNode,
                  config.samplerConfig,
                  config.samplerConfig,
                  SampleConnectionFlags.CONNECT_EL,
                  epsilon,
                  si.flags,
                  ScatteringComponent.SCATTERING_ALL,
                  dirEL
                );

                if (config.reflectionSampling === RayTracingSamplingMode.CLASSICAL_SAMPLING) {
                  weight = 1.0;
                }
                else {
                  cl = MultipleImportanceSampling.power(config.nextEventSamples * lightNode.getPdfFromPrev());

                  if (si.DoneSomePreviousBounce(prevNode)) {
                    nrs = si.nrSamplesAfter;
                  }
                  else {
                    nrs = si.nrSamplesBefore;
                  }

                  cr = MultipleImportanceSampling.power(nrs * lightNode.getPdfFromNext());

                  if (lightNode.getDepth() >= config.samplerConfig.minDepth) {
                    cr *= MultipleImportanceSampling.power(lightNode.getRrPdfFromNext());
                  }

                  weight = MultipleImportanceSampling.weight(cl, cr);
                }

                factor = weight * geom / (lightNode.getPdfFromPrev() * config.nextEventSamples);
                radiance.scalarProductScaled(prevNode.getBsdfEval(), factor, lightNode.getBsdfEval());

                result.add(result, radiance);
              }

              siCurrent++;
              if (siCurrent < config.siOthersCount) {
                si = config.siOthers[siCurrent]!;
              }
            }
          }
        }

        if (config.lightMode === RayTracingLightMode.ALL_LIGHTS) {
          lightsToDo = nes.ActivateNextUnit();
        }
        else {
          lightsToDo = false;
        }
      }
    }
    return result;
  }

  private static stochasticRaytracerGetRadiance(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    thisNode: SimpleRaytracingPathNode,
    config: StochasticRaytracingConfiguration,
    readout: StorageReadout,
    usedScatterSamples: number,
    radianceMethod: RadianceMethod | null,
    smoothShading: boolean,
    epsilon: number
  ): ColorRgbMutable {
    const result = new ColorRgbMutable();
    let radiance = new ColorRgbMutable();
    let edfFlags = 0x01 | 0x02 | 0x04;

    if (thisNode.getRayType() === PathRayType.ENVIRONMENT) {
      let weight = 1;
      let cr: number;
      let cl: number;
      let doWeight = true;

      if (thisNode.getDepth() <= 1) {
        doWeight = false;
      }

      if (config.reflectionSampling === RayTracingSamplingMode.CLASSICAL_SAMPLING) {
        doWeight = false;
      }

      if (!config.backgroundSampling) {
        doWeight = false;
      }

      if (doWeight) {
        const prevNode = thisNode.previous() as SimpleRaytracingPathNode;
        cl = config.nextEventSamples *
          config.samplerConfig.neSampler!.evalPDF(camera, prevNode, thisNode, epsilon);
        cl = MultipleImportanceSampling.power(cl);
        cr = usedScatterSamples * thisNode.getPdfFromPrev();
        cr = MultipleImportanceSampling.power(cr);
        weight = MultipleImportanceSampling.weight(cr, cl);
      }

      const position = thisNode.previous()!.hit.getPoint();
      const bkgRad = RpkBackground.backgroundRadiance(sceneBackground, position, thisNode.getInDirF(), null);
      bkgRad.scale(weight);
      return bkgRad;
    }
    else {
      // The emitting material of the hit, null without material or emission
      const thisMaterial: PhongMaterial | null = thisNode.hit.getMaterial();
      const thisEdf: PhongMaterial | null = thisMaterial !== null && thisMaterial.hasEmission() ? thisMaterial : null;

      result.clear();

      // A configuration without a radiance method stores nothing
      if ((readout === StorageReadout.READ_NOW) && (config.siStorage.flags !== 0) && radianceMethod !== null) {
        if (radianceMethod.className === RadianceMethodAlgorithm.PHOTON_MAP) {
          const photonMapMethod = radianceMethod as PhotonMapRadianceMethod;
          if (config.radMode === RayTracingRadMode.STORED_PHOTON_MAP) {
            const dist2 = thisNode.hit.getPoint().distanceSquared(thisNode.previous()!.hit.getPoint());

            if (dist2 > StochasticRaytracer.PHOTON_MAP_MIN_DIST2) {
              radiance = photonMapMethod.getNodeGRadiance(thisNode, epsilon);
            }
            else {
              radiance.clear();
              readout = StorageReadout.SCATTER;
            }
          }
          else {
            radiance = photonMapMethod.getNodeGRadiance(thisNode, epsilon);
          }
        }
        else {
          const u = [0.0];
          const v = [0.0];

          const position = thisNode.hit.getPoint();
          thisNode.hit.getPatch()!.uv(position, u, v);

          radiance = radianceMethod.getRadiance(
            camera,
            thisNode.hit.getPatch() as Patch,
            u[0]!,
            v[0]!,
            thisNode.getInDirF(),
            smoothShading, epsilon
          );

          let diffEmit: ColorRgbMutable;
          if (thisEdf === null) {
            diffEmit = new ColorRgbMutable();
            diffEmit.clear();
          }
          else {
            const shadingPointOk = [false];
            const thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
            if (!shadingPointOk[0]) {
              diffEmit = new ColorRgbMutable(0.0, 0.0, 0.0);
            }
            else {
              diffEmit = new ColorRgbMutable(thisEdf.emissionEvaluate(thisShadingPoint, thisNode.getInDirF(), ScatteringComponent.REFLECTION_DIFFUSE, null));
            }
          }

          radiance.subtract(radiance, diffEmit);
        }

        result.add(result, radiance);
      }

      if ((config.radMode === RayTracingRadMode.STORED_PHOTON_MAP) && readout === StorageReadout.SCATTER) {
        const photonMapMethod = radianceMethod as PhotonMapRadianceMethod;
        radiance = photonMapMethod.getNodeCRadiance(thisNode, epsilon);
        result.add(result, radiance);
      }

      radiance = StochasticRaytracer.srGetDirectRadiance(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, config, readout, epsilon);
      result.add(result, radiance);

      radiance = StochasticRaytracer.stochasticRaytracerGetScatteredRadiance(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        thisNode,
        config,
        readout,
        radianceMethod,
        smoothShading, epsilon
      );
      result.add(result, radiance);

      if (config.radMode === RayTracingRadMode.STORED_PHOTON_MAP
        && radianceMethod !== null && radianceMethod.className === RadianceMethodAlgorithm.PHOTON_MAP
        && (readout === StorageReadout.READ_NOW)
        && !(config.siStorage.DoneThisBounce(thisNode.previous() as SimpleRaytracingPathNode))) {
        edfFlags = 0;
      }

      if ((thisEdf !== null) && (edfFlags !== 0)) {
        let weight: number;
        let cr: number;
        let cl: number;
        let col: ColorRgbMutable;
        let doWeight = true;

        if (thisNode.getDepth() <= 1) {
          doWeight = false;
        }

        if (config.reflectionSampling === RayTracingSamplingMode.CLASSICAL_SAMPLING) {
          doWeight = false;
        }

        if (config.reflectionSampling === RayTracingSamplingMode.PHOTON_MAP_SAMPLING
          && thisNode.getDepth() > 1
          && ((thisNode.previous()!.getUsedComponents() & ScatteringComponent.SCATTERING_SPECULAR) !== 0)) {
          doWeight = false;
        }

        if (doWeight) {
          const prevNode = thisNode.previous() as SimpleRaytracingPathNode;
          cl = config.nextEventSamples *
            config.samplerConfig.neSampler!.evalPDF(camera, prevNode, thisNode, epsilon);
          cl = MultipleImportanceSampling.power(cl);
          cr = usedScatterSamples * thisNode.getPdfFromPrev();
          cr = MultipleImportanceSampling.power(cr);

          weight = MultipleImportanceSampling.weight(cr, cl);
        }
        else {
          weight = 1;
        }

        if (thisEdf === null) {
          col = new ColorRgbMutable();
          col.clear();
        }
        else {
          const shadingPointOk = [false];
          const thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
          if (!shadingPointOk[0]) {
            col = new ColorRgbMutable(0.0, 0.0, 0.0);
          }
          else {
            col = new ColorRgbMutable(thisEdf.emissionEvaluate(thisShadingPoint, thisNode.getInDirF(), edfFlags, null));
          }
        }

        result.addScaled(result, weight, col);
      }
    }

    return result;
  }

  private static calcPixel(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    nx: number,
    ny: number,
    callbackData: StochasticRaytracerCallbackData
  ): ColorRgbMutable {
    const config = callbackData.config;
    const radianceMethod = callbackData.radianceMethod;
    const smoothShading = callbackData.smoothShading;
    const eyeNode = new SimpleRaytracingPathNode();
    const pixelNode = new SimpleRaytracingPathNode();
    const x1 = [0.0];
    const x2 = [0.0];
    let col: ColorRgbMutable;
    const result = new ColorRgbMutable();
    const stratified = new StratifiedSampling2D(config.samplesPerPixel);

    result.clear();

    if (config.doFrameCoherent !== 0 || config.doCorrelatedSampling !== 0) {
      if (config.doCorrelatedSampling !== 0) {
        StochasticRaytracer.srand48(config.baseSeed);
      }
      StochasticRaytracer.drand48();
      config.seedConfig.save(0);
    }

    config.samplerConfig.pointSampler!.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, null as any, eyeNode, 0, 0, Numeric.EPSILON);
    (config.samplerConfig.dirSampler as PixelSampler).SetPixel(camera, nx, ny, null);

    eyeNode.attach(pixelNode);

    for (let i = 0; i < config.samplesPerPixel; i++) {
      stratified.sample(x1, x2, config.sampleSequence);

      if (config.samplerConfig.dirSampler!.sample(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        null,
        eyeNode,
        pixelNode,
        x1[0]!,
        x2[0]!, Numeric.EPSILON
      )
        && ((pixelNode.getRayType() !== PathRayType.ENVIRONMENT) || (config.backgroundDirect))) {
        pixelNode.assignBsdfAndNormal();

        if (config.doFrameCoherent !== 0 || config.doCorrelatedSampling !== 0) {
          config.seedConfig.save(pixelNode.getDepth());
        }

        col = StochasticRaytracer.stochasticRaytracerGetRadiance(
          camera,
          sceneQuery,
          sceneSceneQueryWorkspace,
          sceneBackground,
          pixelNode,
          config,
          config.initialReadout,
          config.samplesPerPixel,
          radianceMethod,
          smoothShading,
          Numeric.EPSILON
        );

        if (config.doFrameCoherent !== 0 || config.doCorrelatedSampling !== 0) {
          config.seedConfig.Restore(pixelNode.getDepth());
        }

        col.scale(pixelNode.getGeometricFactor() / pixelNode.getPdfFromPrev());
        result.add(result, col);
      }
    }

    const factor = ScreenBuffer.computeFluxToRadFactor(camera, nx, ny, Numeric.EPSILON) / config.samplesPerPixel;

    result.scale(factor);
    if (config.screen !== null) {
      config.screen.add(nx, ny, result);
    }

    if (config.doFrameCoherent !== 0 || config.doCorrelatedSampling !== 0) {
      config.seedConfig.Restore(0);
    }

    return result;
  }

  private static srand48(seed: number): void {
    Rand48.srand48(seed);
  }

  private static drand48(): number {
    return Rand48.drand48();
  }
}
