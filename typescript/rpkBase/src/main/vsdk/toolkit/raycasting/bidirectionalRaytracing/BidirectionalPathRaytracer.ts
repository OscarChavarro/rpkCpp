import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { StratifiedSampling2D } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { ScreenBuffer } from "../../scene/builder/ScreenBuffer";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { Scene } from "../../scene/Scene";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { BsdfComp } from "../common/BsdfComp";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { RayTools } from "../common/RayTools";
import { RayTracer } from "../common/RayTracer";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BsdfSampler } from "../raytracing/BsdfSampler";
import { EyeSampler } from "../raytracing/EyeSampler";
import { PixelSampler } from "../raytracing/PixelSampler";
import { SampleConnectionFlags } from "../raytracing/SampleConnectionFlags";
import { Sampler } from "../raytracing/Sampler";
import { SamplerConfig } from "../raytracing/SamplerConfig";
import { ScreenIterate } from "../raytracing/ScreenIterate";
import { BidirectionalPathRaytracerConfig } from "./BidirectionalPathRaytracerConfig";
import { BidirectionalPathTracingConfiguration } from "./BidirectionalPathTracingConfiguration";
import { BidirectionalPathTracingState } from "./BidirectionalPathTracingState";
import { BiPath } from "./BiPath";
import { DensityBuffer } from "./DensityBuffer";
import { ImportantLightSampler } from "./ImportantLightSampler";
import { LDSpar } from "./LDSpar";
import { LeSpar } from "./LeSpar";
import { LightDirSampler } from "./LightDirSampler";
import { LightList } from "./LightList";
import { SparList } from "./SparList";
import { UniformLightSampler } from "./UniformLightSampler";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class BidirectionalPathRaytracer extends RayTracer {
  private static readonly STRINGS_SIZE = 300;
  private static override readonly name = "Bidirectional Path Tracing";

  private bidirectionalPathState: BidirectionalPathTracingState;
  private lightList: LightList | null;

  private static copyBsdfComp(source: BsdfComp | null): BsdfComp {
    const copy = new BsdfComp();

    if (source === null) {
      return copy;
    }

    const src = source.asArray();
    const dst = copy.asArray();

    for (let i = 0; i < src.length && i < dst.length; i++) {
      dst[i]!.set(src[i]!.getRed(), src[i]!.getGreen(), src[i]!.getBlue());
    }

    return copy;
  }

  private static assignBsdfComp(destination: BsdfComp | null, source: BsdfComp | null): void {
    if (destination === null || source === null) {
      return;
    }

    const src = source.asArray();
    const dst = destination.asArray();

    for (let i = 0; i < src.length && i < dst.length; i++) {
      dst[i]!.set(src[i]!.getRed(), src[i]!.getGreen(), src[i]!.getBlue());
    }
  }

  private static formatWithInt(format: string, value: number): string {
    return format.replace("%d", `${value}`);
  }

  public constructor(inBidirectionalPathState: BidirectionalPathTracingState, inLightList: LightList | null) {
    super();
    this.bidirectionalPathState = inBidirectionalPathState;
    this.lightList = inLightList;
  }

  public override defaults(): void {
    // Defaults are owned by the caller-provided BidirectionalPathTracingState instance.
  }

  public override getName(): string {
    return BidirectionalPathRaytracer.name;
  }

  public override initialize(lightPatches: ArrayList<Patch>): void {
    this.lightList = new LightList(lightPatches);
  }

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

    const camera = scene.camera;
    const sceneQuery = scene.getSceneQuery();
    const sceneSceneQueryWorkspace = scene.getSceneQueryWorkspace();
    const sceneBackground = scene.background;

    if (camera === null || sceneQuery === null || sceneSceneQueryWorkspace === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "BidirectionalPathRaytracer::execute", "Scene camera/voxel grid not available");
      return;
    }

    const config = new BidirectionalPathTracingConfiguration();
    config.toneMapOptions = toneMapOptions;

    if (config.toneMapOptions === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "BidirectionalPathRaytracer::execute", "Tone mapping context not provided");
      return;
    }

    config.baseConfig = new BidirectionalPathRaytracerConfig();
    config.baseConfig.copyFrom(this.bidirectionalPathState.baseConfig);
    config.baseConfig.totalSamples =
      this.bidirectionalPathState.baseConfig.samplesPerPixel * globalThis.Math.trunc(camera.getViewportXSize()) * globalThis.Math.trunc(camera.getViewportYSize());

    config.dBuffer = null;

    config.eyeConfig.pointSampler = new EyeSampler();
    config.eyeConfig.dirSampler = new PixelSampler();
    config.eyeConfig.surfaceSampler = new BsdfSampler();
    config.eyeConfig.surfaceSampler.SetComputeFromNextPdf(true);
    config.eyeConfig.surfaceSampler.SetComputeBsdfComponents(this.bidirectionalPathState.baseConfig.useSpars !== 0);

    if (this.bidirectionalPathState.baseConfig.sampleImportantLights !== 0) {
      config.eyeConfig.neSampler = new ImportantLightSampler(this.lightList);
    }
    else {
      config.eyeConfig.neSampler = new UniformLightSampler(this.lightList);
    }

    config.eyeConfig.minDepth = this.bidirectionalPathState.baseConfig.minimumPathDepth;

    if (this.bidirectionalPathState.baseConfig.maximumEyePathDepth < 1) {
      process.stderr.write("Maximum Eye Path Length too small (<1), using 1\n");
      config.eyeConfig.maxDepth = 1;
    }
    else {
      config.eyeConfig.maxDepth = this.bidirectionalPathState.baseConfig.maximumEyePathDepth;
    }

    config.lightConfig.pointSampler = new UniformLightSampler(this.lightList);
    config.lightConfig.dirSampler = new LightDirSampler();
    config.lightConfig.surfaceSampler = new BsdfSampler();
    config.lightConfig.surfaceSampler.SetComputeFromNextPdf(true);
    config.lightConfig.surfaceSampler.SetComputeBsdfComponents(this.bidirectionalPathState.baseConfig.useSpars !== 0);

    config.lightConfig.minDepth = this.bidirectionalPathState.baseConfig.minimumPathDepth;
    config.lightConfig.maxDepth = this.bidirectionalPathState.baseConfig.maximumLightPathDepth;
    config.lightConfig.neSampler = null;

    const raySampler = new CameraRaySampler(camera);
    config.screen = new ScreenBuffer(null, raySampler, config.toneMapOptions);
    config.screen.setFactor(1.0);

    config.eyePath = null;
    config.lightPath = null;

    let leSpar: LeSpar | null = null;
    let ldSpar: LDSpar | null = null;

    if (this.bidirectionalPathState.baseConfig.useSpars !== 0) {
      const sc = config.sparConfig;

      sc.baseConfig = config.baseConfig;

      config.sparList = new SparList();

      leSpar = new LeSpar();
      ldSpar = new LDSpar();

      sc.leSpar = leSpar;
      sc.ldSpar = ldSpar;
      sc.radianceMethod = radianceMethod;
      sc.camera = raySampler;
      sc.smoothShading = smoothShading;
      sc.epsilon = epsilon;

      leSpar.init(sc, radianceMethod);
      ldSpar.init(sc, radianceMethod);

      config.sparList!.addFirst(leSpar);
      config.sparList!.addFirst(ldSpar);
    }

    if (this.bidirectionalPathState.saveSubsequentImages !== 0) {
      this.doBptAndSubsequentImages(raySampler, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config);
    }
    else if (config.baseConfig.doDensityEstimation !== 0) {
      this.doBptDensityEstimation(raySampler, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, epsilon);
    }
    else if (this.bidirectionalPathState.baseConfig.progressiveTracing === 0) {
      ScreenIterate.sequential(
        raySampler,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        BidirectionalPathRaytracer.bpCalcPixel,
        config,
        config.toneMapOptions
      );
    }
    else {
      ScreenIterate.progressive(
        raySampler,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        BidirectionalPathRaytracer.bpCalcPixel,
        config,
        config.toneMapOptions
      );
    }

    config.screen.render();

    if (ip !== null) {
      config.screen.writeFile(ip);
    }

    this.bidirectionalPathState.lastScreen = config.screen;

    if (this.bidirectionalPathState.baseConfig.useSpars !== 0) {
      config.sparList = null;
      leSpar = null;
      ldSpar = null;
    }

    config.eyeConfig.pointSampler = null;
    config.eyeConfig.dirSampler = null;
    config.eyeConfig.surfaceSampler = null;
    config.eyeConfig.neSampler = null;
    config.lightConfig.pointSampler = null;
    config.lightConfig.dirSampler = null;
    config.lightConfig.surfaceSampler = null;

    if (config.dBuffer !== null) {
      config.dBuffer = null;
    }

    config.baseConfig = null;
  }

  public override saveImage(imageOutputTarget: ImageOutputTarget): boolean {
    if (imageOutputTarget !== null && this.bidirectionalPathState.lastScreen !== null) {
      this.bidirectionalPathState.lastScreen.sync();
      this.bidirectionalPathState.lastScreen.writeFile(imageOutputTarget);
      return true;
    }
    return false;
  }

  public override terminate(): void {
    this.bidirectionalPathState.lastScreen = null;
    if (this.lightList !== null) {
      this.lightList = null;
    }
  }

  private static spikeCheck(color: ColorRgbMutable): boolean {
    const colAvg = color.average();

    if (colAvg > 60000.0) {
      process.stdout.write("Spike\n");
      return true;
    }

    if (colAvg < 0.0) {
      process.stdout.write("Negative");
      return true;
    }

    return false;
  }

  private static addWithSpikeCheck(
    config: BidirectionalPathTracingConfiguration,
    path: BiPath,
    nx: number,
    ny: number,
    pixX: number,
    pixY: number,
    f: ColorRgbMutable,
    epsilon: number,
    radSample = false
  ): void {
    void path;

    if (config.baseConfig !== null && config.baseConfig.doDensityEstimation !== 0) {
      let rs: ScreenBuffer;
      let ds: ScreenBuffer;
      let db: DensityBuffer | null;
      let baseSize: number;

      if (radSample) {
        rs = config.ref2 as ScreenBuffer;
        ds = config.dest2 as ScreenBuffer;
        db = config.dBuffer2;
        baseSize = 1.5;
      }
      else {
        rs = config.ref as ScreenBuffer;
        ds = config.dest as ScreenBuffer;
        db = config.dBuffer;
        baseSize = 5.0;
      }

      if (config.deStoreHits && db !== null) {
        db.add(pixX, pixY, f, epsilon);
      }
      else {
        let center = new Vector2Dd();
        const g = new ColorRgbMutable();

        center = center.withX(pixX);
        center = center.withY(pixY);

        const factor = rs.getPixXSize() * rs.getPixYSize() * config.baseConfig.totalSamples;

        if (f.average() > epsilon) {
          g.scaledCopy(factor, f);

          config.kernel.varCover(
            center,
            g,
            rs,
            ds,
            config.baseConfig.totalSamples,
            config.scaleSamples,
            epsilon,
            baseSize
          );
        }
        return;
      }
    }

    if (config.baseConfig !== null && config.baseConfig.eliminateSpikes !== 0) {
      if (!BidirectionalPathRaytracer.spikeCheck(f)) {
        (config.screen as ScreenBuffer).add(nx, ny, f);
      }
    }
    else {
      (config.screen as ScreenBuffer).add(nx, ny, f);
    }
  }

  private static handlePathX0(
    camera: CameraRaySampler,
    sceneBackground: RpkBackground | null,
    config: BidirectionalPathTracingConfiguration,
    path: BiPath,
    epsilon: number
  ): void {
    if (config.baseConfig === null || path.eyeEndNode === null) {
      return;
    }

    // The emitting material where the eye path ends, null without material or emission
    const endingMaterial: PhongMaterial | null = path.eyeEndNode.hit.getMaterial();
    const endingEdf: PhongMaterial | null = endingMaterial !== null && endingMaterial.hasEmission() ? endingMaterial : null;

    const endingInEnvironment = path.eyeEndNode.getRayType() === PathRayType.ENVIRONMENT;
    const hasEnvironmentBackground = endingInEnvironment && sceneBackground !== null;

    const oldBsdfEval = new ColorRgbMutable();
    const fRad = new ColorRgbMutable();

    let f: ColorRgbMutable;
    let factor: number;
    let pdfLNE: number;
    let oldPdfLNE: number;
    let oldPDFLightEval: number;
    let oldPDFDirEval: number;
    let oldRRPDFLightEval: number;
    let oldRRPDFDirEval: number;

    const pdf = [1.0];
    const weight = [1.0];

    let oldBsdfComp: BsdfComp;
    let eyePrevNode: SimpleRaytracingPathNode;

    if (path.eyeSize > config.baseConfig.maximumPathDepth) {
      return;
    }

    if (endingEdf !== null || hasEnvironmentBackground || config.baseConfig.useSpars !== 0) {
      const eyeEndNode = path.eyeEndNode;

      eyePrevNode = eyeEndNode.previous() as SimpleRaytracingPathNode;

      oldBsdfEval.set(eyeEndNode.getBsdfEval().getRed(), eyeEndNode.getBsdfEval().getGreen(), eyeEndNode.getBsdfEval().getBlue());
      oldBsdfComp = BidirectionalPathRaytracer.copyBsdfComp(eyeEndNode.bsdfComp);
      oldPDFLightEval = eyeEndNode.getPdfFromNext();

      oldPDFDirEval = eyePrevNode.getPdfFromNext();

      oldRRPDFLightEval = eyeEndNode.getRrPdfFromNext();
      oldRRPDFDirEval = eyePrevNode.getRrPdfFromNext();

      oldPdfLNE = path.pdfLNE;

      eyeEndNode.bsdfComp.Clear();

      if (endingEdf !== null) {
        const shadingPointOk = [false];
        const endShadingPoint = eyeEndNode.hit.shadingPoint(shadingPointOk, epsilon);
        if (!shadingPointOk[0]) {
          eyeEndNode.setBsdfEval(new ColorRgbMutable(0.0, 0.0, 0.0));
        }
        else {
          eyeEndNode.setBsdfEval(new ColorRgbMutable(endingEdf.emissionEvaluate(endShadingPoint, eyeEndNode.getInDirF(), ScatteringComponent.ALL, null)));
        }

        eyeEndNode.bsdfComp.Fill(
          eyeEndNode.getBsdfEval(),
          ScatteringComponent.REFLECTION_DIFFUSE
        );

        if (config.lightConfig.maxDepth > 0) {
          eyeEndNode.setPdfFromNext((config.lightConfig.pointSampler as Sampler).evalPDF(camera, eyeEndNode, eyeEndNode, epsilon));
          eyeEndNode.setRrPdfFromNext(1.0);
        }
        else {
          eyeEndNode.setPdfFromNext(0.0);
          eyeEndNode.setRrPdfFromNext(0.0);
        }

        if (config.lightConfig.maxDepth > 1) {
          eyePrevNode.setPdfFromNext((config.lightConfig.dirSampler as Sampler).evalPDF(camera, eyeEndNode, eyePrevNode, epsilon));
          eyePrevNode.setRrPdfFromNext(1.0);
        }
        else {
          eyePrevNode.setPdfFromNext(0.0);
          eyePrevNode.setRrPdfFromNext(0.0);
        }

        if (
          config.baseConfig.sampleImportantLights !== 0
          && config.lightConfig.maxDepth > 0
          && path.eyeSize > 2
        ) {
          pdfLNE = (config.eyeConfig.neSampler as Sampler).evalPDF(camera, eyePrevNode, eyeEndNode, epsilon);
        }
        else {
          pdfLNE = eyeEndNode.getPdfFromNext();
        }

        path.pdfLNE = pdfLNE;
      }
      else if (hasEnvironmentBackground) {
        eyeEndNode.setBsdfEval(RpkBackground.backgroundRadiance(
          sceneBackground,
          eyeEndNode.hit.getPoint(),
          eyeEndNode.getInDirF(),
          null
        ));
        eyeEndNode.bsdfComp.Fill(
          eyeEndNode.getBsdfEval(),
          ScatteringComponent.REFLECTION_DIFFUSE
        );

        eyeEndNode.setPdfFromNext(0.0);
        eyeEndNode.setRrPdfFromNext(0.0);

        eyePrevNode.setPdfFromNext(0.0);
        eyePrevNode.setRrPdfFromNext(0.0);

        path.pdfLNE = 0.0;
      }

      path.geomConnect = 1.0;

      if (config.baseConfig.useSpars !== 0) {
        f = new ColorRgbMutable();
        (config.sparList as SparList).handlePath(config.sparConfig, path, fRad, f);
        factor = 1.0;
      }
      else {
        f = path.evalRadiance();
        factor = path.evalPdfAndWeight(config.baseConfig, pdf, weight);
      }

      factor *= config.fluxToRadFactor / config.baseConfig.samplesPerPixel;

      if (config.baseConfig.useSpars !== 0) {
        fRad.scale(factor);
        BidirectionalPathRaytracer.addWithSpikeCheck(
          config,
          path,
          config.pixelX,
          config.pixelY,
          config.xSample,
          config.ySample,
          fRad,
          epsilon,
          true
        );
        f.scale(factor);
        BidirectionalPathRaytracer.addWithSpikeCheck(
          config,
          path,
          config.pixelX,
          config.pixelY,
          config.xSample,
          config.ySample,
          f,
          epsilon,
          false
        );
      }
      else {
        f.scale(factor);
        BidirectionalPathRaytracer.addWithSpikeCheck(
          config,
          path,
          config.pixelX,
          config.pixelY,
          config.xSample,
          config.ySample,
          f, epsilon
        );
      }

      path.pdfLNE = oldPdfLNE;
      eyeEndNode.getBsdfEval().set(oldBsdfEval.getRed(), oldBsdfEval.getGreen(), oldBsdfEval.getBlue());
      BidirectionalPathRaytracer.assignBsdfComp(eyeEndNode.bsdfComp, oldBsdfComp);
      eyeEndNode.setPdfFromNext(oldPDFLightEval);
      eyePrevNode.setPdfFromNext(oldPDFDirEval);
      eyeEndNode.setRrPdfFromNext(oldRRPDFLightEval);
      eyePrevNode.setRrPdfFromNext(oldRRPDFDirEval);
    }
  }

  private static computeNeFluxEstimate(
    camera: CameraRaySampler,
    config: BidirectionalPathTracingConfiguration,
    path: BiPath,
    epsilon: number,
    pPdf: number[] | null,
    pWeight: number[] | null,
    fRad: ColorRgbMutable | null
  ): ColorRgbMutable {
    const eyeEndNode = path.eyeEndNode as SimpleRaytracingPathNode;
    const lightEndNode = path.lightEndNode as SimpleRaytracingPathNode;

    const eyePrevNode = eyeEndNode.previous();
    const lightPrevNode = lightEndNode.previous();

    const oldBsdfL = new ColorRgbMutable();
    const oldBsdfE = new ColorRgbMutable();

    let oldPdfLP = 0.0;
    let oldPdfEP = 0.0;
    let oldRRPdfLP = 0.0;
    let oldRRPdfEP = 0.0;

    oldBsdfL.set(lightEndNode.getBsdfEval().getRed(), lightEndNode.getBsdfEval().getGreen(), lightEndNode.getBsdfEval().getBlue());
    const oldBsdfCompL = BidirectionalPathRaytracer.copyBsdfComp(lightEndNode.bsdfComp);

    oldBsdfE.set(eyeEndNode.getBsdfEval().getRed(), eyeEndNode.getBsdfEval().getGreen(), eyeEndNode.getBsdfEval().getBlue());
    const oldBsdfCompE = BidirectionalPathRaytracer.copyBsdfComp(eyeEndNode.bsdfComp);

    const oldPdfL = lightEndNode.getPdfFromNext();
    const oldRRPdfL = lightEndNode.getRrPdfFromNext();

    if (lightPrevNode !== null) {
      oldPdfLP = lightPrevNode.getPdfFromNext();
      oldRRPdfLP = lightPrevNode.getRrPdfFromNext();
    }

    const oldPdfE = eyeEndNode.getPdfFromNext();
    const oldRRPdfE = eyeEndNode.getRrPdfFromNext();

    if (eyePrevNode !== null) {
      oldPdfEP = eyePrevNode.getPdfFromNext();
      oldRRPdfEP = eyePrevNode.getRrPdfFromNext();
    }

    path.geomConnect = SamplerConfig.pathNodeConnect(
      camera,
      eyeEndNode,
      lightEndNode,
      config.eyeConfig,
      config.lightConfig,
      SampleConnectionFlags.CONNECT_EL
        | SampleConnectionFlags.CONNECT_LE
        | SampleConnectionFlags.FILL_OTHER_PDF,
      epsilon,
      ScatteringComponent.SCATTERING_ALL,
      ScatteringComponent.SCATTERING_ALL,
      path.dirEL
    );

    path.dirLE = path.dirEL.multiply(-1.0);

    let f: ColorRgbMutable;

    if (config.baseConfig !== null && config.baseConfig.useSpars !== 0) {
      const localFRad = fRad !== null ? fRad : new ColorRgbMutable();
      f = new ColorRgbMutable();
      (config.sparList as SparList).handlePath(config.sparConfig, path, localFRad, f);
      if (fRad === null) {
        localFRad.clear();
      }
    }
    else {
      f = path.evalRadiance();

      const factor = path.evalPdfAndWeight(config.baseConfig as BidirectionalPathRaytracerConfig, pPdf, pWeight);
      f.scale(factor);
    }

    lightEndNode.getBsdfEval().set(oldBsdfL.getRed(), oldBsdfL.getGreen(), oldBsdfL.getBlue());
    BidirectionalPathRaytracer.assignBsdfComp(lightEndNode.bsdfComp, oldBsdfCompL);

    eyeEndNode.getBsdfEval().set(oldBsdfE.getRed(), oldBsdfE.getGreen(), oldBsdfE.getBlue());
    BidirectionalPathRaytracer.assignBsdfComp(eyeEndNode.bsdfComp, oldBsdfCompE);

    lightEndNode.setPdfFromNext(oldPdfL);
    lightEndNode.setRrPdfFromNext(oldRRPdfL);

    if (lightPrevNode !== null) {
      lightPrevNode.setPdfFromNext(oldPdfLP);
      lightPrevNode.setRrPdfFromNext(oldRRPdfLP);
    }

    eyeEndNode.setPdfFromNext(oldPdfE);
    eyeEndNode.setRrPdfFromNext(oldRRPdfE);

    if (eyePrevNode !== null) {
      eyePrevNode.setPdfFromNext(oldPdfEP);
      eyePrevNode.setRrPdfFromNext(oldRRPdfEP);
    }

    return f;
  }

  private static handlePathXx(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    config: BidirectionalPathTracingConfiguration,
    path: BiPath,
    epsilon: number
  ): void {
    if (
      config.baseConfig === null
      || path.eyeEndNode === null
      || path.lightEndNode === null
    ) {
      return;
    }

    let oldPdfLNE = 0.0;
    const pdf = [0.0];
    const weight = [0.0];

    const fRad = new ColorRgbMutable();

    const newLightNode = new SimpleRaytracingPathNode();
    let oldLightPath: SimpleRaytracingPathNode | null = null;
    let oldLightEndNode: SimpleRaytracingPathNode | null = null;
    let oldLightSize = 0;

    if ((path.eyeSize + path.lightSize) > config.baseConfig.maximumPathDepth) {
      return;
    }

    const doLNE = path.lightSize === 1 && config.baseConfig.sampleImportantLights !== 0;

    if (doLNE) {
      oldLightPath = path.lightPath;
      oldLightSize = path.lightSize;
      oldLightEndNode = path.lightEndNode;

      path.lightPath = newLightNode;

      newLightNode.setPdfFromPrev(0.0);
      newLightNode.setPdfFromNext(0.0);

      // The C++ port passes drand48() twice as arguments and gcc evaluates
      // function arguments right to left, so the first draw is the x2
      // parameter and the second one is x1.
      const lneX2 = Rand48.drand48();
      const lneX1 = Rand48.drand48();

      if (!(config.eyeConfig.neSampler as Sampler).sample(
        camera,
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        sceneBackground,
        null,
        path.eyeEndNode,
        newLightNode,
        lneX1,
        lneX2, epsilon
      )) {
        path.lightPath = oldLightPath;
        return;
      }

      oldPdfLNE = path.pdfLNE;
      path.pdfLNE = newLightNode.getPdfFromPrev();
      newLightNode.setPdfFromPrev((config.lightConfig.pointSampler as Sampler).evalPDF(camera, newLightNode, newLightNode, epsilon));

      path.lightEndNode = newLightNode;
    }

    if (RayTools.pathNodesVisible(sceneQuery, sceneWorldSceneQueryWorkspace, path.eyeEndNode, path.lightEndNode, epsilon)) {
      const f = BidirectionalPathRaytracer.computeNeFluxEstimate(camera, config, path, epsilon, pdf, weight, fRad);

      const factor = config.fluxToRadFactor / config.baseConfig.samplesPerPixel;
      f.scale(factor);
      BidirectionalPathRaytracer.addWithSpikeCheck(
        config,
        path,
        config.pixelX,
        config.pixelY,
        config.xSample,
        config.ySample,
        f, epsilon
      );

      if (config.baseConfig.useSpars !== 0) {
        fRad.scale(factor);
        BidirectionalPathRaytracer.addWithSpikeCheck(
          config,
          path,
          config.pixelX,
          config.pixelY,
          config.xSample,
          config.ySample,
          fRad,
          epsilon,
          true
        );
      }
    }

    if (doLNE) {
      path.lightPath = oldLightPath;
      path.lightSize = oldLightSize;
      path.lightEndNode = oldLightEndNode;
      path.pdfLNE = oldPdfLNE;
    }
  }

  private static handlePath1X(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    config: BidirectionalPathTracingConfiguration,
    path: BiPath,
    epsilon: number
  ): void {
    if (
      config.baseConfig === null
      || config.lightPath === null
      || path.eyeEndNode === null
      || path.lightEndNode === null
      || config.screen === null
    ) {
      return;
    }

    if ((path.eyeSize + path.lightSize) > config.baseConfig.maximumPathDepth) {
      return;
    }

    const oldPdfLNE = path.pdfLNE;
    path.pdfLNE = config.lightPath.getPdfFromPrev();

    const pixX = [0.0];
    const pixY = [0.0];

    if (RayTools.eyeNodeVisible(
      camera,
      sceneQuery,
      sceneSceneQueryWorkspace,
      path.eyeEndNode,
      path.lightEndNode,
      pixX,
      pixY, epsilon
    )) {
      const nx = [0];
      const ny = [0];

      const fRad = new ColorRgbMutable();
      const pdf = [0.0];
      const weight = [0.0];

      const f = BidirectionalPathRaytracer.computeNeFluxEstimate(camera, config, path, epsilon, pdf, weight, fRad);

      config.screen.getPixel(pixX[0]!, pixY[0]!, nx, ny);

      const factor = ScreenBuffer.computeFluxToRadFactor(camera, nx[0]!, ny[0]!, epsilon) / config.baseConfig.totalSamples;
      f.scale(factor);

      BidirectionalPathRaytracer.addWithSpikeCheck(config, path, nx[0]!, ny[0]!, pixX[0]!, pixY[0]!, f, epsilon);

      if (config.baseConfig.useSpars !== 0) {
        fRad.scale(factor);
        BidirectionalPathRaytracer.addWithSpikeCheck(config, path, nx[0]!, ny[0]!, pixX[0]!, pixY[0]!, fRad, epsilon, true);
      }
    }

    path.pdfLNE = oldPdfLNE;
  }

  private static bpCombinePaths(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    config: BidirectionalPathTracingConfiguration,
    epsilon: number
  ): void {
    if (config.eyePath === null || config.baseConfig === null) {
      return;
    }

    let eyeSize: number;
    let lightSize: number;
    let eyeSubPathDone: boolean;
    let lightSubPathDone: boolean;

    let eyeEndNode: SimpleRaytracingPathNode;
    let lightEndNode: SimpleRaytracingPathNode | null;

    const eyePath = config.eyePath;
    const lightPath = config.lightPath;

    const path = new BiPath();

    if (config.lightPath !== null) {
      if (config.baseConfig.sampleImportantLights !== 0 && lightPath!.next() !== null) {
        config.pdfLNE = (config.eyeConfig.neSampler as Sampler).evalPDF(
          camera,
          lightPath!.next() as SimpleRaytracingPathNode,
          lightPath as SimpleRaytracingPathNode, epsilon
        );
      }
      else {
        config.pdfLNE = lightPath!.getPdfFromPrev();
      }
    }
    else {
      config.pdfLNE = 0.0;
    }

    path.eyePath = eyePath;
    path.lightPath = lightPath;
    path.pdfLNE = config.pdfLNE;

    eyeSubPathDone = false;
    eyeSize = 1;
    eyeEndNode = eyePath;

    while (!eyeSubPathDone) {
      if (eyeSize > 1) {
        path.eyeSize = eyeSize;
        path.eyeEndNode = eyeEndNode;
        path.lightSize = 0;
        path.lightEndNode = null;

        BidirectionalPathRaytracer.handlePathX0(camera, sceneBackground, config, path, epsilon);
      }

      lightSubPathDone = lightPath === null;
      lightSize = 1;
      lightEndNode = lightPath;

      while (!lightSubPathDone) {
        path.eyeSize = eyeSize;
        path.eyeEndNode = eyeEndNode;
        path.lightSize = lightSize;
        path.lightEndNode = lightEndNode;

        if (eyeSize > 1) {
          BidirectionalPathRaytracer.handlePathXx(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, path, epsilon);
        }
        else {
          BidirectionalPathRaytracer.handlePath1X(camera, sceneQuery, sceneSceneQueryWorkspace, config, path, epsilon);
        }

        if ((lightEndNode as SimpleRaytracingPathNode).ends()) {
          lightSubPathDone = true;
        }
        else {
          lightSize++;
          lightEndNode = (lightEndNode as SimpleRaytracingPathNode).next();
        }
      }

      if (eyeEndNode.ends()) {
        eyeSubPathDone = true;
      }
      else {
        eyeSize++;
        eyeEndNode = eyeEndNode.next() as SimpleRaytracingPathNode;
      }
    }
  }

  private static bpCalcPixel(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    nx: number,
    ny: number,
    config: BidirectionalPathTracingConfiguration
  ): ColorRgbMutable {

    const x1 = [0.0];
    const x2 = [0.0];

    const result = new ColorRgbMutable();
    result.clear();

    if (config.baseConfig === null || config.screen === null) {
      return result;
    }

    const stratifiedSampling2D = new StratifiedSampling2D(config.baseConfig.samplesPerPixel);

    if (config.eyePath === null) {
      config.eyePath = new SimpleRaytracingPathNode();
    }

    (config.eyeConfig.pointSampler as Sampler).sample(
      camera,
      sceneQuery,
      sceneSceneQueryWorkspace,
      sceneBackground,
      null,
      null,
      config.eyePath,
      0,
      0, Numeric.EPSILON
    );

    (config.eyeConfig.dirSampler as PixelSampler).SetPixel(camera, nx, ny, null);

    let pixNode = config.eyePath.next();

    if (pixNode === null) {
      pixNode = new SimpleRaytracingPathNode();
      config.eyePath.attach(pixNode);
    }

    let nextNode = pixNode.next();
    if (nextNode === null) {
      nextNode = new SimpleRaytracingPathNode();
      pixNode.attach(nextNode);
    }

    config.pixelX = nx;
    config.pixelY = ny;
    config.fluxToRadFactor = ScreenBuffer.computeFluxToRadFactor(camera, nx, ny, Numeric.EPSILON);

    for (let i = 0; i < config.baseConfig.samplesPerPixel; i++) {
      if (config.eyeConfig.maxDepth > 1) {
        stratifiedSampling2D.sample(x1, x2);

        config.eyePath.setRayType(PathRayType.STARTS);

        const tmpVec2D = config.screen.getPixelCenter(globalThis.Math.trunc(x1[0]!), globalThis.Math.trunc(x2[0]!));
        config.xSample = tmpVec2D.x();
        config.ySample = tmpVec2D.y();

        if ((config.eyeConfig.dirSampler as Sampler).sample(
          camera,
          sceneQuery,
          sceneSceneQueryWorkspace,
          sceneBackground,
          null,
          config.eyePath,
          pixNode,
          x1[0]!,
          x2[0]!, Numeric.EPSILON
        )) {
          pixNode.assignBsdfAndNormal();
          config.eyeConfig.tracePathDefault(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, Numeric.EPSILON);
        }
      }
      else {
        config.eyePath.setRayType(PathRayType.STOPS);
      }

      if (config.lightConfig.maxDepth > 0) {
        config.lightPath = config.lightConfig.tracePathDefault(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config.lightPath, Numeric.EPSILON);
      }
      else {
        config.lightPath = null;
      }

      BidirectionalPathRaytracer.bpCombinePaths(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config, Numeric.EPSILON);
    }

    let src: ColorRgbMutable;
    if (config.baseConfig.doDensityEstimation !== 0) {
      if (config.dBuffer !== null) {
        src = config.screen.get(nx, ny);
      }
      else {
        src = (config.dest as ScreenBuffer).get(nx, ny);
      }
    }
    else {
      src = config.screen.get(nx, ny);
    }

    result.set(src.getRed(), src.getGreen(), src.getBlue());
    return result;
  }

  private doBptAndSubsequentImages(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    config: BidirectionalPathTracingConfiguration
  ): void {
    if (config.baseConfig === null || config.toneMapOptions === null || config.screen === null) {
      return;
    }

    let nrIterations = globalThis.Math.trunc(
      globalThis.Math.log(this.bidirectionalPathState.baseConfig.samplesPerPixel)
      / globalThis.Math.log(2.0)
    );
    const maxSamples = globalThis.Math.pow(2.0, nrIterations);

    nrIterations += 1;

    process.stdout.write(
      `nrIter ${nrIterations}, maxSamples ${globalThis.Math.trunc(maxSamples)}, origSamples ${this.bidirectionalPathState.baseConfig.samplesPerPixel}\n`
    );

    process.stdout.write(`Base name '${this.bidirectionalPathState.baseFilename}'\n`);

    const baseFilename = this.bidirectionalPathState.baseFilename ?? "";
    const lastOcc = baseFilename.lastIndexOf(".");

    let format1: string;
    let format2: string;

    if (lastOcc < 0) {
      format1 = `${baseFilename}%d.tif`;
      format2 = `${baseFilename}%d.ppm.gz`;
    }
    else {
      const prefix = baseFilename.substring(0, lastOcc);
      const suffix = baseFilename.substring(lastOcc);
      format1 = `${prefix}%d${suffix}`;
      format2 = "";
    }

    process.stdout.write(`Format 1 '${format1}'\n`);
    process.stdout.write(`Format 2 '${format2}'\n`);

    let currentSamples = 1;
    let totalSamples = 1;

    for (let i = 0; i < nrIterations; i++) {
      if (i > 0) {
        config.screen.scaleRadiance(0.5);
        config.screen.setAddScaleFactor(0.5);
      }

      config.baseConfig.samplesPerPixel = currentSamples;
      config.baseConfig.totalSamples = currentSamples * globalThis.Math.trunc(camera.getViewportXSize()) * globalThis.Math.trunc(camera.getViewportYSize());

      ScreenIterate.sequential(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        BidirectionalPathRaytracer.bpCalcPixel,
        config,
        config.toneMapOptions
      );

      config.screen.render();

      if (format1.length > 0) {
        const filename = BidirectionalPathRaytracer.formatWithInt(format1, totalSamples);
        config.screen.writeFile(filename);
      }

      if (format2.length > 0) {
        const filename = BidirectionalPathRaytracer.formatWithInt(format2, totalSamples);
        config.screen.writeFile(filename);
      }

      if (i > 0) {
        currentSamples *= 2;
      }

      totalSamples += currentSamples;
    }
  }

  private doBptDensityEstimation(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    config: BidirectionalPathTracingConfiguration,
    epsilon: number
  ): void {
    if (config.baseConfig === null || config.toneMapOptions === null) {
      return;
    }

    let fileName = "";

    config.ref = new ScreenBuffer(null, camera, config.toneMapOptions);
    config.dest = new ScreenBuffer(null, camera, config.toneMapOptions);

    config.ref.setFactor(1.0);
    config.dest.setFactor(1.0);

    config.dBuffer = new DensityBuffer(config.ref, config.baseConfig);

    if (config.baseConfig.useSpars !== 0) {
      config.ref2 = new ScreenBuffer(null, camera, config.toneMapOptions);
      config.dest2 = new ScreenBuffer(null, camera, config.toneMapOptions);

      config.ref2.setFactor(1.0);
      config.dest2.setFactor(1.0);

      config.dBuffer2 = new DensityBuffer(config.ref2, config.baseConfig);
    }
    else {
      config.ref2 = null;
      config.dest2 = null;
      config.dBuffer2 = null;
    }

    config.baseConfig.samplesPerPixel = 1;
    config.baseConfig.totalSamples =
      config.baseConfig.samplesPerPixel * config.ref.getHRes() * config.ref.getVRes();

    config.deStoreHits = true;

    ScreenIterate.sequential(
      camera,
      sceneQuery,
      sceneSceneQueryWorkspace,
      sceneBackground,
      BidirectionalPathRaytracer.bpCalcPixel,
      config,
      config.toneMapOptions
    );

    config.dBuffer.reconstruct();
    config.ref.render();

    if (config.dBuffer2 !== null) {
      config.dBuffer2.reconstruct();
      config.ref2!.render();
    }

    config.dBuffer.reconstructVariable(config.dest, epsilon, 5.0);
    config.dest.render();

    if (config.dBuffer2 !== null) {
      config.dBuffer2.reconstructVariable(config.dest2 as ScreenBuffer, epsilon, 1.5);
      config.dest2!.render();
    }

    config.dBuffer = null;

    if (config.dBuffer2 !== null) {
      config.dBuffer2 = null;
    }

    config.deStoreHits = false;

    const numberOfIterations = globalThis.Math.floor(
      globalThis.Math.log(this.bidirectionalPathState.baseConfig.samplesPerPixel)
      / globalThis.Math.log(2.0)
    );

    const maxSamples = globalThis.Math.pow(2.0, numberOfIterations);

    process.stdout.write(`Doing ${numberOfIterations} iterations, thus ${globalThis.Math.trunc(maxSamples)} samples per pixel\n`);

    const oldSPP = config.baseConfig.samplesPerPixel;
    let newSPP = oldSPP;
    let oldTotalSPP = oldSPP;
    let newTotalSPP = oldTotalSPP + newSPP;

    for (let i = 1; i <= numberOfIterations; i++) {
      process.stdout.write(`Doing run with ${newSPP} samples, ${oldTotalSPP} samples already done\n`);

      config.ref.copy(config.dest, camera);

      if (config.ref2 !== null) {
        config.ref2.copy(config.dest2 as ScreenBuffer, camera);
      }

      config.dest.scaleRadiance(oldTotalSPP / newTotalSPP);
      config.dest.setAddScaleFactor(newSPP / newTotalSPP);

      if (config.dest2 !== null) {
        config.dest2.scaleRadiance(oldTotalSPP / newTotalSPP);
        config.dest2.setAddScaleFactor(newSPP / newTotalSPP);
      }

      config.baseConfig.samplesPerPixel = newSPP;
      config.baseConfig.totalSamples =
        config.baseConfig.samplesPerPixel * config.ref.getHRes() * config.ref.getVRes();

      config.scaleSamples = newTotalSPP;

      ScreenIterate.sequential(
        camera,
        sceneQuery,
        sceneSceneQueryWorkspace,
        sceneBackground,
        BidirectionalPathRaytracer.bpCalcPixel,
        config,
        config.toneMapOptions
      );

      config.dest.render();
      fileName = `deScreen${newTotalSPP}.ppm.gz`;

      if (config.dest2 !== null) {
        config.dest2.render();
        fileName = `de2Screen${newTotalSPP}.ppm.gz`;

        (config.screen as ScreenBuffer).merge(config.dest, config.dest2, camera);
        (config.screen as ScreenBuffer).render();
        fileName = `deMRGScreen${newTotalSPP}.ppm.gz`;
      }
      else {
        (config.screen as ScreenBuffer).copy(config.dest, camera);
      }

      newSPP = newSPP * 2;
      oldTotalSPP = newTotalSPP;
      newTotalSPP = oldTotalSPP + newSPP;
    }

    config.dest = null;
    config.ref = null;

    if (config.ref2 !== null) {
      config.ref2 = null;
    }

    if (config.dest2 !== null) {
      config.dest2 = null;
    }

    if (fileName.length > BidirectionalPathRaytracer.STRINGS_SIZE) {
      fileName = fileName.substring(0, BidirectionalPathRaytracer.STRINGS_SIZE);
    }
  }
}
