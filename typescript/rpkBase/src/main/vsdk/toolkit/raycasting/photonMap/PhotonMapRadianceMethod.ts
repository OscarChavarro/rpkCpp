import { Random48 } from "../../common/Random48";
import { OutputStream } from "vitral/dist/java/io/OutputStream";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { StringBuilder } from "vitral/dist/java/lang/StringBuilder";
import { System } from "../../../../java/lang/System";
import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { RendererConfiguration } from "../../render/RendererConfiguration";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { PhongBidirectionalScatteringDistributionFunction } from "../../material/PhongBidirectionalScatteringDistributionFunction";
import { ScreenBuffer } from "../../render/ScreenBuffer";
import { Background } from "../../scene/Background";
import { Camera } from "../../scene/Camera";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { RadianceMethodAlgorithm } from "../../scene/RadianceMethodAlgorithm";
import { Scene } from "../../scene/Scene";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Element } from "../../environment/geometry/elements/Element";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { BiPath } from "../bidirectionalRaytracing/BiPath";
import { LightDirSampler } from "../bidirectionalRaytracing/LightDirSampler";
import { LightList } from "../bidirectionalRaytracing/LightList";
import { UniformLightSampler } from "../bidirectionalRaytracing/UniformLightSampler";
import { BsdfComp } from "../common/BsdfComp";
import { RayTools } from "../common/RayTools";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BsdfSampler } from "../raytracing/BsdfSampler";
import { EyeSampler } from "../raytracing/EyeSampler";
import { SampleConnectionFlags } from "../raytracing/SampleConnectionFlags";
import { SamplerConfig } from "../raytracing/SamplerConfig";
import { SurfaceSampler } from "../raytracing/SurfaceSampler";
import { ImportanceMap } from "./ImportanceMap";
import { Photon } from "./Photon";
import { PhotonFlags } from "./PhotonFlags";
import { PhotonMap } from "./PhotonMap";
import { PhotonMapConfig } from "./PhotonMapConfig";
import { PhotonMapDensityControlOption } from "./PhotonMapDensityControlOption";
import { PhotonMapImportance } from "./PhotonMapImportance";
import { PhotonMapSampler } from "./PhotonMapSampler";
import { PhotonMapState } from "./PhotonMapState";
import { RadiosityReturnOption } from "./RadiosityReturnOption";
import { ScreenSampler } from "./ScreenSampler";
import { ScatteringComponent } from "vitral/dist/vsdk/toolkit/environment/material/ScatteringComponent";
import { BsdfComponentInfo } from "../../material/BsdfComponentInfo";

// To adjust photonMapGetRadiance returns
export class PhotonMapRadianceMethod extends RadianceMethod {
  private static readonly STRING_LENGTH = 1000;
  private static doingLocalRayCasting = false;

  private readonly photonMapState: PhotonMapState;
  private readonly photonMapConfig: PhotonMapConfig;

  private static appendStatsText(buffer: StringBuilder, offset: number[], format: string, ...args: unknown[]): void {
    if (offset[0]! >= PhotonMapRadianceMethod.STRING_LENGTH - 1) {
      return;
    }

    let text: string;
    try {
      text = JavaString.format(format, ...args).toString();
    }
    catch (_e) {
      text = format;
    }

    const available = PhotonMapRadianceMethod.STRING_LENGTH - offset[0]!;
    if (available <= 0) {
      return;
    }

    if (text.length >= available) {
      buffer.append(text, 0, available - 1);
      offset[0] = PhotonMapRadianceMethod.STRING_LENGTH - 1;
    }
    else {
      buffer.append(text);
      offset[0]! += text.length;
    }
  }

  public constructor(inPhotonMapState: PhotonMapState, inPhotonMapConfig: PhotonMapConfig) {
    super();
    this.photonMapState = inPhotonMapState;
    this.photonMapConfig = inPhotonMapConfig;

    this.photonMapState.setDefaults();
    this.className = RadianceMethodAlgorithm.PHOTON_MAP;
  }

  public override getRadianceMethodName(): string {
    return "Photon map";
  }

  public override parseOptions(argc: number[], argv: string[]): void {
    void argc;
    void argv;
  }

  /**
For counting how much CPU time was used for the computations
*/
  private photonMapRadiosityUpdateCpuSecs(): void {
    const t = Number(process.hrtime.bigint());
    this.photonMapState.cpuSecs += (t - this.photonMapState.lastClock) / 1_000_000_000.0;
    this.photonMapState.lastClock = t;
  }

  public override createPatchData(patch: Patch): Element | null {
    if (patch === null) {
      return null;
    }
    return null;
  }

  public override destroyPatchData(patch: Patch): void {
    if (patch === null) {
      return;
    }
  }

  private photonMapChooseSurfaceSampler(): SurfaceSampler {
    if (this.photonMapState.usePhotonMapSampler !== 0) {
      return new PhotonMapSampler();
    }
    return new BsdfSampler();
  }

  /**
Initializes the computations for the current scene (if any)
*/
  public override initialize(scene: Scene, toneMapOptions: ToneMappingContext): void {
    process.stderr.write("Photon map activated\n");

    if (toneMapOptions === null || scene.camera === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "PhotonMapRadianceMethod::initialize", "Tone mapping context or camera not provided");
      return;
    }

    this.photonMapState.lastClock = Number(process.hrtime.bigint());
    this.photonMapState.cpuSecs = 0.0;
    this.photonMapState.sceneArea = scene.getRadiometry().getTotalArea();
    this.photonMapState.gIterationNumber = 0;
    this.photonMapState.cIterationNumber = 0;
    this.photonMapState.i_iteration_nr = 0;
    this.photonMapState.iterationNumber = 0;
    this.photonMapState.runStopNumber = 0;
    this.photonMapState.totalGPaths = 0;
    this.photonMapState.totalCPaths = 0;
    this.photonMapState.totalIPaths = 0;

    this.photonMapConfig.screen = new ScreenBuffer(null, scene.camera, toneMapOptions);

    const lightPatches = new ArrayList<Patch>();
    for (let i = 0; scene.lightSourcePatchList !== null && i < scene.lightSourcePatchList.length; i++) {
      lightPatches.add(scene.lightSourcePatchList[i]!);
    }
    this.photonMapConfig.lightList = new LightList(lightPatches);

    this.photonMapConfig.lightConfig.releaseVars();
    this.photonMapConfig.eyeConfig.releaseVars();

    let cfg = this.photonMapConfig.eyeConfig;

    cfg.pointSampler = new EyeSampler();
    cfg.dirSampler = new ScreenSampler();
    cfg.surfaceSampler = this.photonMapChooseSurfaceSampler();
    cfg.surfaceSampler.SetComputeFromNextPdf(false);
    cfg.neSampler = null;

    cfg.minDepth = 1;
    cfg.maxDepth = 1;

    cfg = this.photonMapConfig.lightConfig;

    cfg.pointSampler = new UniformLightSampler(this.photonMapConfig.lightList);
    cfg.dirSampler = new LightDirSampler();
    cfg.surfaceSampler = this.photonMapChooseSurfaceSampler();
    cfg.surfaceSampler.SetComputeFromNextPdf(false);

    cfg.minDepth = this.photonMapState.minimumLightPathDepth;
    cfg.maxDepth = this.photonMapState.maximumLightPathDepth;

    this.photonMapState.rayStatistics.clear();

    this.photonMapConfig.map = new PhotonMap(
      this.photonMapState,
      [this.photonMapState.reconGPhotons],
      this.photonMapState.precomputeGIrradiance !== 0
    );

    this.photonMapConfig.importanceMap = new ImportanceMap(
      this.photonMapState,
      [this.photonMapState.reconIPhotons],
      [this.photonMapState.gImpScale]
    );

    this.photonMapConfig.importanceCMap = new ImportanceMap(
      this.photonMapState,
      [this.photonMapState.reconIPhotons],
      [this.photonMapState.cImpScale]
    );

    this.photonMapConfig.causticMap = new PhotonMap(this.photonMapState, [this.photonMapState.reconCPhotons]);
  }

  private static cloneColor(c: ColorRgbMutable): ColorRgbMutable {
    return new ColorRgbMutable(c.r, c.g, c.b);
  }

  private static cloneBsdfComp(comp: BsdfComp): BsdfComp {
    const copy = new BsdfComp();
    for (let i = 0; i < copy.comp.length; i++) {
      copy.comp[i]!.set(comp.comp[i]!.r, comp.comp[i]!.g, comp.comp[i]!.b);
    }
    return copy;
  }

  /**
Adapted from bi-directional path, this is a bit overkill for here
*/
  private photonMapDoComputePixelFluxEstimate(
    camera: Camera,
    config: PhotonMapConfig,
    radianceMethod: RadianceMethod,
    epsilon: number
  ): ColorRgbMutable {
    void radianceMethod;
    const bp = config.biPath;
    const eyeEndNode = bp.m_eyeEndNode as SimpleRaytracingPathNode;
    const lightEndNode = bp.m_lightEndNode as SimpleRaytracingPathNode;
    const eyePrevNode = eyeEndNode.previous();
    const lightPrevNode = lightEndNode.previous();

    const oldBsdfL = PhotonMapRadianceMethod.cloneColor(lightEndNode.m_bsdfEval);
    const oldBsdfCompL = PhotonMapRadianceMethod.cloneBsdfComp(lightEndNode.m_bsdfComp);

    const oldBsdfE = PhotonMapRadianceMethod.cloneColor(eyeEndNode.m_bsdfEval);
    const oldBsdfCompE = PhotonMapRadianceMethod.cloneBsdfComp(eyeEndNode.m_bsdfComp);

    const oldPdfL = lightEndNode.m_pdfFromNext;
    const oldRRPdfL = lightEndNode.m_rrPdfFromNext;

    let oldPdfLP = 0.0;
    let oldRRPdfLP = 0.0;
    if (lightPrevNode !== null) {
      oldPdfLP = lightPrevNode.m_pdfFromNext;
      oldRRPdfLP = lightPrevNode.m_rrPdfFromNext;
    }

    const oldPdfE = eyeEndNode.m_pdfFromNext;
    const oldRRPdfE = eyeEndNode.m_rrPdfFromNext;

    let oldPdfEP = 0.0;
    let oldRRPdfEP = 0.0;
    if (eyePrevNode !== null) {
      oldPdfEP = eyePrevNode.m_pdfFromNext;
      oldRRPdfEP = eyePrevNode.m_rrPdfFromNext;
    }

    bp.m_geomConnect = SamplerConfig.pathNodeConnect(
      camera,
      eyeEndNode,
      lightEndNode,
      config.eyeConfig,
      config.lightConfig,
      SampleConnectionFlags.CONNECT_EL | SampleConnectionFlags.CONNECT_LE,
      epsilon,
      BsdfComponentInfo.BSDF_ALL_COMPONENTS,
      BsdfComponentInfo.BSDF_ALL_COMPONENTS,
      bp.m_dirEL
    );

    bp.m_dirLE = bp.m_dirEL.multiply(-1.0);

    const f = bp.evalRadiance();
    const factor = 1.0 / bp.evalPdfAcc();
    f.scale(factor);

    lightEndNode.m_bsdfEval.set(oldBsdfL.r, oldBsdfL.g, oldBsdfL.b);
    lightEndNode.m_bsdfComp = oldBsdfCompL;

    eyeEndNode.m_bsdfEval.set(oldBsdfE.r, oldBsdfE.g, oldBsdfE.b);
    eyeEndNode.m_bsdfComp = oldBsdfCompE;

    lightEndNode.m_pdfFromNext = oldPdfL;
    lightEndNode.m_rrPdfFromNext = oldRRPdfL;

    if (lightPrevNode !== null) {
      lightPrevNode.m_pdfFromNext = oldPdfLP;
      lightPrevNode.m_rrPdfFromNext = oldRRPdfLP;
    }

    eyeEndNode.m_pdfFromNext = oldPdfE;
    eyeEndNode.m_rrPdfFromNext = oldRRPdfE;

    if (eyePrevNode !== null) {
      eyePrevNode.m_pdfFromNext = oldPdfEP;
      eyePrevNode.m_rrPdfFromNext = oldRRPdfEP;
    }

    return f;
  }

  /**
Test next event estimator to the screen. The result is standard
particle tracing, although constructing global & caustic together
does not give correct display
*/
  private photonMapDoScreenNEE(
    camera: Camera,
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    config: PhotonMapConfig,
    radianceMethod: RadianceMethod,
    epsilon: number
  ): void {
    if (config.currentMap === config.importanceMap) {
      return;
    }
    if (config.screen === null) {
      return;
    }

    const bp = config.biPath;
    if (bp.m_eyeEndNode === null || bp.m_lightEndNode === null) {
      return;
    }

    const nx = [0];
    const ny = [0];
    const pixX = [0.0];
    const pixY = [0.0];

    if (RayTools.eyeNodeVisible(
      camera,
      sceneQuery,
      sceneWorldSceneQueryWorkspace,
      bp.m_eyeEndNode,
      bp.m_lightEndNode,
      pixX,
      pixY, epsilon
    )) {
      const f = this.photonMapDoComputePixelFluxEstimate(camera, config, radianceMethod, epsilon);
      config.screen.getPixel(pixX[0]!, pixY[0]!, nx, ny);

      let factor: number;
      if (config.currentMap === config.map) {
        factor = ScreenBuffer.computeFluxToRadFactor(camera, nx[0]!, ny[0]!, epsilon) / this.photonMapState.totalGPaths;
      }
      else {
        factor = ScreenBuffer.computeFluxToRadFactor(camera, nx[0]!, ny[0]!, epsilon) / this.photonMapState.totalCPaths;
      }

      f.scale(factor);
      config.screen.add(nx[0]!, ny[0]!, f);
    }
  }

  /**
Store a photon. Some acceptance tests are performed first
*/
  private photonMapDoPhotonStore(
    camera: Camera,
    node: SimpleRaytracingPathNode,
    power: ColorRgbMutable,
    epsilon: number
  ): boolean {
    if (node.m_hit.getPatch() !== null && node.m_hit.getPatch()!.material !== null) {
      const bsdf = node.m_hit.getPatch()!.material!.getBsdf();

      if (!PhotonMap.zeroAlbedo(
        bsdf,
        node.m_hit,
        ScatteringComponent.REFLECTION_DIFFUSE
          | ScatteringComponent.TRANSMISSION_DIFFUSE
          | ScatteringComponent.REFLECTION_GLOSSY
          | ScatteringComponent.TRANSMISSION_GLOSSY, epsilon
      )) {
        const photon = new Photon(node.m_hit.getPoint(), power, node.m_inDirF);

        let flags = 0;
        if (node.m_depth === 1) {
          flags |= PhotonFlags.DIRECT_LIGHT_PHOTON;
        }

        if (this.photonMapState.densityControl === PhotonMapDensityControlOption.NO_DENSITY_CONTROL) {
          if (this.photonMapConfig.currentMap === null) {
            return false;
          }
          return this.photonMapConfig.currentMap.addPhoton(photon, node.m_hit.getNormal(), flags);
        }

        let reqDensity: number;
        if (this.photonMapState.densityControl === PhotonMapDensityControlOption.CONSTANT_RD) {
          reqDensity = this.photonMapState.constantRD;
        }
        else {
          if (this.photonMapConfig.currentImpMap === null) {
            return false;
          }
          reqDensity = this.photonMapConfig.currentImpMap.getRequiredDensity(
            camera,
            node.m_hit.getPoint(),
            node.m_hit.getNormal()
          );
        }

        if (this.photonMapConfig.currentMap === null) {
          return false;
        }
        return this.photonMapConfig.currentMap.DC_AddPhoton(photon, node.m_hit, reqDensity, flags);
      }
    }
    return false;
  }

  /**
Handle one path : store at all end positions and for testing, connect to the eye
*/
  private photonMapHandlePath(
    camera: Camera,
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    config: PhotonMapConfig,
    radianceMethod: RadianceMethod,
    epsilon: number
  ): void {
    const bp: BiPath = config.biPath;
    const accPower = new ColorRgbMutable();

    bp.m_lightSize = 1;
    let currentNode = bp.m_lightPath;
    if (currentNode === null || bp.m_eyePath === null) {
      return;
    }

    bp.m_eyeSize = 1;
    bp.m_eyeEndNode = bp.m_eyePath;
    bp.m_geomConnect = 1.0;

    let lDone = false;
    accPower.setMonochrome(1.0);

    while (!lDone && currentNode !== null) {
      const factor = currentNode.m_G / currentNode.m_pdfFromPrev;
      accPower.scale(factor);

      if (config.currentMap === config.map) {
        if (bp.m_lightSize > 1 && this.photonMapDoPhotonStore(camera, currentNode, accPower, epsilon)) {
          bp.m_lightEndNode = currentNode;
          this.photonMapDoScreenNEE(camera, sceneQuery, sceneWorldSceneQueryWorkspace, config, radianceMethod, epsilon);
        }
      }
      else {
        if (bp.m_lightSize > 2 && this.photonMapDoPhotonStore(camera, currentNode, accPower, epsilon)) {
          bp.m_lightEndNode = currentNode;
          this.photonMapDoScreenNEE(camera, sceneQuery, sceneWorldSceneQueryWorkspace, config, radianceMethod, epsilon);
        }
      }

      if (!currentNode.ends()) {
        accPower.selfScalarProduct(currentNode.m_bsdfEval);

        currentNode = currentNode.next();
        bp.m_lightSize++;
      }
      else {
        lDone = true;
      }
    }
  }

  private photonMapTracePath(
    camera: Camera,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: Background | null,
    config: PhotonMapConfig,
    bsdfFlags: number,
    epsilon: number
  ): void {
    config.biPath.m_eyePath = config.eyeConfig.tracePathDefault(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, config.biPath.m_eyePath, epsilon);

    let path = config.biPath.m_lightPath;

    let x1 = Random48.drand48();
    let x2 = Random48.drand48();

    path = config.lightConfig.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, path, x1, x2, bsdfFlags, epsilon);
    if (path === null) {
      return;
    }

    config.biPath.m_lightPath = path;

    path.ensureNext();

    const node = path.next() as SimpleRaytracingPathNode;
    x1 = Random48.drand48();
    x2 = Random48.drand48();

    if (config.lightConfig.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, node, x1, x2, bsdfFlags, epsilon) !== null) {
      node.ensureNext();
      config.lightConfig.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, node.next(), epsilon, bsdfFlags);
    }
  }

  private photonMapTracePaths(
    camera: Camera,
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: Background | null,
    config: PhotonMapConfig,
    numberOfPaths: number,
    epsilon: number,
    bsdfFlags: number,
    radianceMethod: RadianceMethod
  ): void {
    for (let i = 0; i < numberOfPaths; i++) {
      this.photonMapTracePath(camera, sceneQuery, sceneWorldSceneQueryWorkspace, sceneBackground, config, bsdfFlags, epsilon);
      this.photonMapHandlePath(camera, sceneQuery, sceneWorldSceneQueryWorkspace, config, radianceMethod, epsilon);
    }
  }

  private photonMapBRRealIteration(
    camera: Camera,
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: Background | null,
    radianceMethod: RadianceMethod,
    epsilon: number
  ): void {
    this.photonMapState.iterationNumber++;

    process.stderr.write(`PhotonMapRadianceMethod Iteration ${this.photonMapState.iterationNumber}\n`);

    if ((this.photonMapState.iterationNumber > 1)
      && (this.photonMapState.doGlobalMap !== 0 || this.photonMapState.doCausticMap !== 0)) {
      const scaleFactor = (this.photonMapState.iterationNumber - 1.0) / this.photonMapState.iterationNumber;
      this.photonMapConfig.screen?.scaleRadiance(scaleFactor);
    }

    if (this.photonMapState.densityControl === PhotonMapDensityControlOption.IMPORTANCE_RD
      && this.photonMapState.doImportanceMap !== 0) {
      this.photonMapState.i_iteration_nr++;
      this.photonMapConfig.currentMap = this.photonMapConfig.importanceMap;
      this.photonMapState.totalIPaths = this.photonMapState.i_iteration_nr * this.photonMapState.iPathsPerIteration;
      this.photonMapConfig.currentMap?.setTotalPaths(this.photonMapState.totalIPaths);
      this.photonMapConfig.importanceCMap?.setTotalPaths(this.photonMapState.totalIPaths);

      PhotonMapImportance.tracePotentialPaths(
        camera,
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        sceneBackground,
        this.photonMapState.iPathsPerIteration,
        this.photonMapState,
        this.photonMapConfig, epsilon
      );

      process.stderr.write(
        `Total potential paths : ${this.photonMapState.totalIPaths}, Total rays ${this.photonMapState.rayStatistics.getRays()}\n`
      );
    }

    if (this.photonMapState.doGlobalMap !== 0) {
      this.photonMapState.gIterationNumber++;
      this.photonMapConfig.currentMap = this.photonMapConfig.map;
      this.photonMapState.totalGPaths = this.photonMapState.gIterationNumber * this.photonMapState.gPathsPerIteration;
      this.photonMapConfig.currentMap?.setTotalPaths(this.photonMapState.totalGPaths);

      this.photonMapConfig.currentImpMap = this.photonMapConfig.importanceMap;

      this.photonMapTracePaths(
        camera,
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        sceneBackground,
        this.photonMapConfig,
        this.photonMapState.gPathsPerIteration,
        epsilon,
        BsdfComponentInfo.BSDF_ALL_COMPONENTS,
        radianceMethod
      );

      System.err.print("Global map: ");
      this.photonMapConfig.map?.printStats(System.err);
    }

    if (this.photonMapState.doCausticMap !== 0) {
      this.photonMapState.cIterationNumber++;
      this.photonMapConfig.currentMap = this.photonMapConfig.causticMap;
      this.photonMapState.totalCPaths = this.photonMapState.cIterationNumber * this.photonMapState.cPathsPerIteration;
      this.photonMapConfig.currentMap?.setTotalPaths(this.photonMapState.totalCPaths);

      this.photonMapConfig.currentImpMap = this.photonMapConfig.importanceCMap;

      this.photonMapTracePaths(
        camera,
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        sceneBackground,
        this.photonMapConfig,
        this.photonMapState.cPathsPerIteration,
        epsilon,
        ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR,
        radianceMethod
      );

      System.err.print("Caustic map: ");
      this.photonMapConfig.causticMap?.printStats(System.err);
    }
  }

  /**
Performs one step of the radiance computations. The goal most often is
to fill in a RGB color for display of each patch and/or vertex. These
colors are used for hardware rendering if the default hardware rendering
method is not updated in this file
*/
  public override doStep(scene: Scene, renderOptions: RendererConfiguration, epsilon: number): boolean {
    void renderOptions;

    if (scene.camera === null || scene.getSceneQuery() === null) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "PhotonMapRadianceMethod::doStep", "Scene camera/voxel grid not available");
      return false;
    }

    this.photonMapState.lastClock = Number(process.hrtime.bigint());

    // The rays of the iteration are counted in the method's statistics
    const workspace = scene.getSceneQueryWorkspace()!;
    const previousStatistics = workspace.getRayStatistics();
    workspace.setRayStatistics(this.photonMapState.rayStatistics);
    this.photonMapBRRealIteration(scene.camera, scene.getSceneQuery()!, workspace, scene.background, this, epsilon);
    workspace.setRayStatistics(previousStatistics);
    this.photonMapRadiosityUpdateCpuSecs();

    this.photonMapState.runStopNumber++;

    return false;
  }

  /**
Undoes the effect of mainInitApplication() and all side-effects of Step()
*/
  public override terminate(scenePatches: Patch[]): void {
    void scenePatches;

    this.photonMapConfig.screen = null;

    this.photonMapConfig.lightConfig.releaseVars();
    this.photonMapConfig.eyeConfig.releaseVars();

    this.photonMapConfig.map = null;
    this.photonMapConfig.importanceMap = null;
    this.photonMapConfig.importanceCMap = null;
    this.photonMapConfig.causticMap = null;
    this.photonMapConfig.lightList = null;
  }

  /**
Returns the radiance emitted in the node related direction
*/
  public getNodeGRadiance(node: SimpleRaytracingPathNode, epsilon: number): ColorRgbMutable {
    if (this.photonMapConfig.map === null) {
      const black = new ColorRgbMutable();
      black.clear();
      return black;
    }
    this.photonMapConfig.map.doBalancing(this.photonMapState.balanceKDTree !== 0);
    return this.photonMapConfig.map.reconstruct(
      node.m_hit,
      node.m_inDirF,
      node.m_useBsdf,
      node.m_inBsdf,
      node.m_outBsdf, epsilon
    );
  }

  /**
Returns the radiance emitted in the node related direction
*/
  public getNodeCRadiance(node: SimpleRaytracingPathNode, epsilon: number): ColorRgbMutable {
    if (this.photonMapConfig.causticMap === null) {
      const black = new ColorRgbMutable();
      black.clear();
      return black;
    }
    this.photonMapConfig.causticMap.doBalancing(this.photonMapState.balanceKDTree !== 0);

    return this.photonMapConfig.causticMap.reconstruct(
      node.m_hit,
      node.m_inDirF,
      node.m_useBsdf,
      node.m_inBsdf,
      node.m_outBsdf, epsilon
    );
  }

  public override getRadiance(
    camera: Camera,
    patch: Patch,
    u: number,
    v: number,
    dir: Vector3Dd,
    renderOptions: RendererConfiguration,
    epsilon: number
  ): ColorRgbMutable {
    void renderOptions;

    const hit = new RpkRayHit();
    const bsdf = patch.material !== null ? patch.material.getBsdf() : null;
    let radiance = new ColorRgbMutable();
    let density: number;

    const point = patch.pointBarycentricMapping(u, v) ?? new Vector3Dd();
    hit.init(patch, point, patch.getNormal(), patch.material);
    const normalHolder = [hit.getNormal()];
    hit.shadingNormal(normalHolder, epsilon);
    const normal = normalHolder[0]!;
    hit.setNormal(normal);

    if (PhotonMap.zeroAlbedo(
      bsdf,
      hit,
      ScatteringComponent.REFLECTION_DIFFUSE
        | ScatteringComponent.TRANSMISSION_DIFFUSE
        | ScatteringComponent.REFLECTION_GLOSSY
        | ScatteringComponent.TRANSMISSION_GLOSSY, epsilon
    )) {
      radiance.clear();
      return radiance;
    }

    let radiosityReturn = RadiosityReturnOption.GLOBAL_RADIANCE;

    if (PhotonMapRadianceMethod.doingLocalRayCasting) {
      radiosityReturn = this.photonMapState.radianceReturn;
    }

    switch (radiosityReturn) {
      case RadiosityReturnOption.GLOBAL_DENSITY:
        radiance = this.photonMapConfig.map !== null ? this.photonMapConfig.map.getDensityColor(hit) : new ColorRgbMutable();
        break;
      case RadiosityReturnOption.CAUSTIC_DENSITY:
        radiance = this.photonMapConfig.causticMap !== null ? this.photonMapConfig.causticMap.getDensityColor(hit) : new ColorRgbMutable();
        break;
      case RadiosityReturnOption.IMPORTANCE_C_DENSITY:
        radiance = this.photonMapConfig.importanceCMap !== null ? this.photonMapConfig.importanceCMap.getDensityColor(hit) : new ColorRgbMutable();
        break;
      case RadiosityReturnOption.IMPORTANCE_G_DENSITY:
        radiance = this.photonMapConfig.importanceMap !== null ? this.photonMapConfig.importanceMap.getDensityColor(hit) : new ColorRgbMutable();
        break;
      case RadiosityReturnOption.REC_C_DENSITY:
        if (this.photonMapConfig.importanceCMap !== null) {
          const nn = hit.getNormal();
          this.photonMapConfig.importanceCMap.doBalancing(this.photonMapState.balanceKDTree !== 0);
          density = this.photonMapConfig.importanceCMap.getRequiredDensity(camera, hit.getPoint(), nn);
          hit.setNormal(nn);
          radiance = PhotonMap.getFalseColor(density, this.photonMapState);
        }
        else {
          radiance.clear();
        }
        break;
      case RadiosityReturnOption.REC_G_DENSITY:
        if (this.photonMapConfig.importanceMap !== null) {
          this.photonMapConfig.importanceMap.doBalancing(this.photonMapState.balanceKDTree !== 0);
          density = this.photonMapConfig.importanceMap.getRequiredDensity(camera, hit.getPoint(), hit.getNormal());
          radiance = PhotonMap.getFalseColor(density, this.photonMapState);
        }
        else {
          radiance.clear();
        }
        break;
      case RadiosityReturnOption.GLOBAL_RADIANCE:
        if (this.photonMapConfig.map !== null) {
          radiance = this.photonMapConfig.map.reconstruct(hit, dir, bsdf, null, bsdf, epsilon);
        }
        else {
          radiance.clear();
        }
        break;
      case RadiosityReturnOption.CAUSTIC_RADIANCE:
        if (this.photonMapConfig.causticMap !== null) {
          radiance = this.photonMapConfig.causticMap.reconstruct(hit, dir, bsdf, null, bsdf, epsilon);
        }
        else {
          radiance.clear();
        }
        break;
      default:
        radiance.clear();
        VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "photonMapGetRadiance", "Unknown radiance return");
    }

    return radiance;
  }

  public override getStats(): string {
    const stats = new StringBuilder();
    const statsOffset = [0];

    PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Photon map Statistics:\n\n");
    PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Ray count %d\n", this.photonMapState.rayStatistics.getRays());
    PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Time %g\n", this.photonMapState.cpuSecs);

    if (this.photonMapConfig.map !== null) {
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Global Map: ");
      this.photonMapConfig.map.getStats(stats, PhotonMapRadianceMethod.STRING_LENGTH);
      statsOffset[0] = globalThis.Math.min(stats.length(), PhotonMapRadianceMethod.STRING_LENGTH - 1);
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "\n");
    }
    if (this.photonMapConfig.causticMap !== null) {
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Caustic Map: ");
      this.photonMapConfig.causticMap.getStats(stats, PhotonMapRadianceMethod.STRING_LENGTH);
      statsOffset[0] = globalThis.Math.min(stats.length(), PhotonMapRadianceMethod.STRING_LENGTH - 1);
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "\n");
    }
    if (this.photonMapConfig.importanceMap !== null) {
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Global Importance Map: ");
      this.photonMapConfig.importanceMap.getStats(stats, PhotonMapRadianceMethod.STRING_LENGTH);
      statsOffset[0] = globalThis.Math.min(stats.length(), PhotonMapRadianceMethod.STRING_LENGTH - 1);
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "\n");
    }
    if (this.photonMapConfig.importanceCMap !== null) {
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "Caustic Importance Map: ");
      this.photonMapConfig.importanceCMap.getStats(stats, PhotonMapRadianceMethod.STRING_LENGTH);
      statsOffset[0] = globalThis.Math.min(stats.length(), PhotonMapRadianceMethod.STRING_LENGTH - 1);
      PhotonMapRadianceMethod.appendStatsText(stats, statsOffset, "\n");
    }

    if (stats.length() >= PhotonMapRadianceMethod.STRING_LENGTH) {
      return stats.toString().substring(0, PhotonMapRadianceMethod.STRING_LENGTH - 1);
    }
    return stats.toString();
  }
}
