import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { PrintStream } from "@vitral/base/java/io/PrintStream";
import { StringBuilder } from "@vitral/base/java/lang/StringBuilder";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { KDTree } from "@vitral/base/vsdk/toolkit/common/dataStructures/KDTree";
import { CoordinateSystem } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/CoordinateSystem";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { IrrPhoton } from "./IrrPhoton";
import { Photon } from "./Photon";
import { PhotonFlags } from "./PhotonFlags";
import { PhotonKDTree } from "./PhotonKDTree";
import { PhotonMapDCAcceptPDFType } from "./PhotonMapDCAcceptPDFType";
import { PhotonMapState } from "./PhotonMapState";
import { SampleGrid2D } from "./SampleGrid2D";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Double } from "@vitral/base/java/lang/Double";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class PhotonMap {
  protected photonMapState: PhotonMapState;
  protected balanced: boolean;
  protected balancingEnabled: boolean;

  protected irradiancePrecomputationEnabled: boolean;
  protected irradianceComputed: boolean;

  protected estimateNrp: number[];
  protected sampleNrp: number;
  protected nrPhotons: number;
  protected totalPhotons: number;
  protected totalPaths: number;

  protected kdtree: PhotonKDTree;

  protected grid: SampleGrid2D;
  protected sampleLastPos: Vector3Dd;

  protected nrpFound: number;
  protected nrpCosinePos: number;

  protected photons: Photon[];
  protected distances: number[];
  protected cosines: number[];
  protected cosinesOk: boolean;

  protected doQuery(
    position: Vector3Dd,
    numberOfPhotons: number,
    maximumRadius: number,
    excludeFlags: number
  ): number;
  protected doQuery(pos: Vector3Dd): number;
  protected doQuery(
    positionOrPos: Vector3Dd,
    numberOfPhotons?: number,
    maximumRadius?: number,
    excludeFlags?: number
  ): number {
    this.cosinesOk = false;

    if (numberOfPhotons !== undefined && maximumRadius !== undefined && excludeFlags !== undefined) {
      return this.kdtree.query(
        positionOrPos,
        numberOfPhotons,
        this.photons,
        this.distances,
        maximumRadius,
        excludeFlags
      );
    }

    return this.kdtree.query(
      positionOrPos,
      this.estimateNrp[0]!,
      this.photons,
      this.distances,
      this.GetMaxR2(),
      0
    );
  }

  protected DoIrradianceQuery(position: Vector3Dd, normal: Vector3Dd, maxR2: number): IrrPhoton | null;
  protected DoIrradianceQuery(position: Vector3Dd, normal: Vector3Dd): IrrPhoton | null;
  protected DoIrradianceQuery(position: Vector3Dd, normal: Vector3Dd, maxR2 = Double.MAX_VALUE): IrrPhoton | null {
    return this.kdtree.normalPhotonQuery(position, normal, 0.8, maxR2);
  }

  protected computeCosines(normal: Vector3Dd): void {
    if (!this.cosinesOk) {
      this.nrpCosinePos = 0;

      for (let i = 0; i < this.nrpFound; i++) {
        const dir = this.photons[i]!.dir();
        this.cosines[i] = dir.dotProduct(normal);
        if (this.cosines[i]! > 0) {
          this.nrpCosinePos++;
        }
      }

      this.cosinesOk = true;
    }
  }

  protected doAddPhoton(photon: Photon, normal: Vector3Dd, flags: number): void {
    if (this.irradiancePrecomputationEnabled) {
      const irrPhoton = new IrrPhoton();
      irrPhoton.copy(photon);
      irrPhoton.setNormal(normal);
      this.kdtree.addIrradiancePhoton(irrPhoton, flags);
    }
    else {
      this.kdtree.addPhoton(photon, flags);
    }
  }

  public static zeroAlbedo(
    bsdf: PhongMaterial | null,
    hit: RpkRayHit,
    flags: number,
    epsilon: number
  ): boolean {
    const shadingPointOk = [false];
    hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
    if (!shadingPointOk[0] || bsdf === null) {
      return true;
    }
    else {
      const color = bsdf.scatteredPower(flags, null);
      return color.average() < epsilon;
    }
  }

  private static getFalseMonochrome(val: number, photonMapState: PhotonMapState): number {
    let max = photonMapState.falseColMax;

    let outVal = val;
    if (photonMapState.falseColLog !== 0) {
      max = globalThis.Math.log(1.0 + max);
      outVal = globalThis.Math.log(1.0 + outVal);
    }

    let tmp = globalThis.Math.min(outVal, max);
    tmp = tmp / max;

    return tmp;
  }

  public static getFalseColor(val: number, photonMapState: PhotonMapState): ColorRgbMutable {
    const col = new ColorRgbMutable();
    let tmp: number;
    let r = 0.0;
    let g = 0.0;
    let b = 0.0;

    if (photonMapState.falseColMono !== 0) {
      tmp = PhotonMap.getFalseMonochrome(val, photonMapState);
      col.set(tmp, tmp, tmp);
      return col;
    }

    let max = photonMapState.falseColMax;
    let outVal = val;

    if (photonMapState.falseColLog !== 0) {
      max = globalThis.Math.log(1.0 + max);
      outVal = globalThis.Math.log(1.0 + outVal);
    }

    tmp = globalThis.Math.min(outVal, max);
    tmp = 3.0 * (tmp / max);

    if (tmp <= 1.0) {
      b = tmp;
    }
    else if (tmp < 2.0) {
      g = tmp - 1.0;
      b = 1.0 - g;
    }
    else {
      r = tmp - 2.0;
      g = 1.0 - r;
    }

    col.set(r, g, b);
    return col;
  }

  public constructor(inPhotonMapState: PhotonMapState, estimate_nrp: number[], doPrecomputeIrradiance: boolean);
  public constructor(inPhotonMapState: PhotonMapState, estimate_nrp: number[]);
  public constructor(inPhotonMapState: PhotonMapState, estimate_nrp: number[], doPrecomputeIrradiance = false) {
    this.photonMapState = inPhotonMapState;
    this.sampleNrp = 0;
    this.nrpCosinePos = 0;

    this.balanced = true;
    this.balancingEnabled = false;

    this.estimateNrp = estimate_nrp ?? [0];

    this.irradiancePrecomputationEnabled = doPrecomputeIrradiance;
    this.irradianceComputed = false;

    this.kdtree = new PhotonKDTree(doPrecomputeIrradiance);

    this.totalPaths = 0;
    this.nrPhotons = 0;
    this.totalPhotons = 0;

    this.grid = new SampleGrid2D(2, 4);
    this.sampleLastPos = new Vector3Dd(Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE);

    this.photons = new Array<Photon>(PhotonMapState.MAXIMUM_RECON_PHOTONS);
    for (let i = 0; i < this.photons.length; i++) {
      this.photons[i] = new Photon();
    }
    this.distances = new Array<number>(PhotonMapState.MAXIMUM_RECON_PHOTONS).fill(0.0);
    this.cosines = new Array<number>(PhotonMapState.MAXIMUM_RECON_PHOTONS).fill(0.0);

    this.nrpFound = 0;
    this.cosinesOk = true;
  }

  public dispose(): void {
    this.photons = [];
    this.distances = [];
    this.cosines = [];
  }

  public setTotalPaths(totalPaths: number): void {
    this.totalPaths = totalPaths;
  }

  public printStats(stream: PrintStream | null): void {
    if (stream === null) {
      return;
    }
    stream.printf("%d stored photons\n", this.nrPhotons);
  }

  public getStats(p: StringBuilder | null, n: number): void {
    if (p === null || n <= 0) {
      return;
    }

    const text = `${this.nrPhotons} stored photons, ${this.totalPhotons} total, ${this.totalPaths} paths\n`;
    const available = globalThis.Math.max(0, n - p.length());
    if (available <= 0) {
      return;
    }
    if (text.length > available) {
      p.append(text, 0, available);
    }
    else {
      p.append(text);
    }
  }

  /**
Adding photons, returns if photon was added
*/
  public addPhoton(photon: Photon, normal: Vector3Dd, flags: number): boolean {
    Rand48.drand48();

    this.doAddPhoton(photon, normal, flags);
    this.nrPhotons++;
    this.totalPhotons++;
    this.balanced = false;
    this.irradianceComputed = false;

    return true;
  }

  private static computeAcceptProb(currentD: number, requiredD: number, photonMapState: PhotonMapState): number {
    if (photonMapState.acceptPdfType === PhotonMapDCAcceptPDFType.STEP) {
      if (currentD > requiredD) {
        return 0.0;
      }
      return 1.0;
    }

    if (photonMapState.acceptPdfType === PhotonMapDCAcceptPDFType.TRANS_COSINE) {
      const ratio = globalThis.Math.min(1.0, currentD / requiredD);
      return 0.5 * (1.0 + globalThis.Math.cos(ratio * globalThis.Math.PI));
    }

    VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "PhotonMap::computeAcceptProb", "Unknown accept pdf type");
    return 0.0;
  }

  public redistribute(photon: Photon): void {
    const deltaPower = new ColorRgbMutable();
    const factor = 1.0 / this.nrpCosinePos;

    const pow = photon.power();
    deltaPower.scaledCopy(factor, pow);

    for (let i = 0; i < this.nrpFound; i++) {
      if (this.cosines[i]! > 0.0) {
        this.photons[i]!.addPower(deltaPower);
      }
    }
  }

  public DC_AddPhoton(photon: Photon, hit: RpkRayHit, requiredD: number, flags: number): boolean {
    let stored: boolean;

    const currentD = this.getCurrentDensity(hit, this.photonMapState.distribPhotons);

    const acceptProb = PhotonMap.computeAcceptProb(currentD, requiredD, this.photonMapState);

    if (Rand48.drand48() < acceptProb) {
      this.doAddPhoton(photon, hit.getNormal(), flags);
      this.nrPhotons++;
      this.balanced = false;
      this.irradianceComputed = false;
      stored = true;
    }
    else {
      stored = false;
      this.redistribute(photon);
    }

    this.totalPhotons++;

    return stored;
  }

  /**
Get a maximum radius^2 to be used when locating photons
*/
  public GetMaxR2(): number {
    const radFraction = 0.03;

    if (this.totalPaths <= 0) {
      return Numeric.HUGE_DOUBLE_VALUE;
    }

    return (
      (this.estimateNrp[0]! * this.photonMapState.sceneArea)
      / (globalThis.Math.PI * this.totalPaths * radFraction)
    );
  }

  public photonPrecomputeIrradiance(camera: CameraRaySampler | null, photon: IrrPhoton): void {
    void camera;

    const irradiance = new ColorRgbMutable();
    irradiance.clear();

    const pos = photon.pos();
    this.nrpFound = this.doQuery(pos);

    if (this.nrpFound > 3) {
      const maxDistance = this.distances[0]!;

      for (let i = 0; i < this.nrpFound; i++) {
        if (photon.Normal().dotProduct(this.photons[i]!.dir()) > 0) {
          const power = this.photons[i]!.power();
          irradiance.add(irradiance, power);
        }
      }

      const factor = 1.0 / (globalThis.Math.PI * globalThis.Math.PI * maxDistance * this.totalPaths);
      irradiance.scale(factor);
    }

    photon.SetIrradiance(irradiance);
  }

  public precomputeIrradiance(): void {
    process.stderr.write("PhotonMap::precomputeIrradiance\n");
    if (this.irradiancePrecomputationEnabled && !this.irradianceComputed) {
      const map = this;
      this.kdtree.iterateIrradiance({
        visit(photon: IrrPhoton): void { map.photonPrecomputeIrradiance(null, photon); }
      });
      this.irradianceComputed = true;
    }
  }

  public irradianceReconstruct(
    hit: RpkRayHit,
    outDir: Vector3Dd,
    diffuseAlbedo: ColorRgbMutable,
    result: ColorRgbMutable
  ): boolean {
    void outDir;

    if (!this.irradianceComputed) {
      this.precomputeIrradiance();
    }

    const normal = hit.getNormal();
    const position = hit.getPoint();
    const photon = this.DoIrradianceQuery(position, normal);
    hit.setNormal(normal);

    if (photon !== null) {
      result.scalarProduct(photon.irradiance, diffuseAlbedo);
      return true;
    }
    return false;
  }

  public reconstruct(
    hit: RpkRayHit,
    outDir: Vector3Dd,
    bsdf: PhongMaterial | null,
    inBsdf: PhongMaterial | null,
    outBsdf: PhongMaterial | null,
    epsilon: number
  ): ColorRgbMutable {
    const result = new ColorRgbMutable();
    const evalColor = new ColorRgbMutable();
    const col = new ColorRgbMutable();

    result.clear();

    let diffuseAlbedo = new ColorRgbMutable();
    let glossyAlbedo = new ColorRgbMutable();

    diffuseAlbedo.clear();
    glossyAlbedo.clear();

    const shadingPointOk = [false];
    const shadingPoint = hit.shadingPoint(shadingPointOk, epsilon);
    if (bsdf !== null && shadingPointOk[0]) {
      diffuseAlbedo = new ColorRgbMutable(bsdf.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null));
      // -- TODO Irradiance pre-computation for diffuse transmission
      glossyAlbedo = new ColorRgbMutable(bsdf.scatteredPower(ScatteringComponent.TRANSMISSION_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY, null));
    }

    this.checkNBalance();

    if (glossyAlbedo.average() < epsilon) {
      if (diffuseAlbedo.average() < epsilon) {
        return result;
      }

      if (this.irradiancePrecomputationEnabled) {
        if (this.irradianceReconstruct(hit, outDir, diffuseAlbedo, result)) {
          return result;
        }
      }
    }

    const position = hit.getPoint();
    this.nrpFound = this.doQuery(position);

    if (this.nrpFound < 3) {
      return result;
    }

      const maxDistance = this.distances[0]!;

    for (let i = 0; i < this.nrpFound; i++) {
      const dir = this.photons[i]!.dir();

      if (bsdf === null || !shadingPointOk[0]) {
        evalColor.clear();
      }
      else {
        const evaluated = bsdf.scatteringEvaluate(
          shadingPoint, inBsdf, outBsdf, outDir, dir,
          ScatteringComponent.SCATTERING_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY);
        evalColor.set(evaluated.getR(), evaluated.getG(), evaluated.getB());
      }
      const power = this.photons[i]!.power();

      col.scalarProduct(evalColor, power);
      result.add(result, col);
    }

    const factor = 1.0 / (globalThis.Math.PI * maxDistance * this.totalPaths);
    result.scale(factor);

    return result;
  }

  public getCurrentDensity(hit: RpkRayHit, nrPhotons: number): number {
    let localNrPhotons = nrPhotons;
    if (localNrPhotons === 0) {
      localNrPhotons = this.estimateNrp[0]!;
    }

    if (localNrPhotons === 0) {
      return 0.0;
    }

    const position = hit.getPoint();
    this.nrpFound = this.doQuery(position, localNrPhotons, this.GetMaxR2(), 0);

    if (this.nrpFound < 3) {
      return 0.0;
    }

    const maxDistance = this.distances[0]!;

    this.computeCosines(hit.getGeometricNormal());

    if (this.nrpCosinePos <= 3) {
      return 0.0;
    }

    return this.nrpCosinePos / (globalThis.Math.PI * maxDistance);
  }

  /**
Return a color coded density of the photon map
*/
  public getDensityColor(hit: RpkRayHit): ColorRgbMutable {
    const density = this.getCurrentDensity(hit, 0);

    return PhotonMap.getFalseColor(density, this.photonMapState);
  }

  public sample(position: Vector3Dd, r: number[], s: number[], coord: CoordinateSystem, flag: number, epsilon: number, n: number): number {
    if (!Numeric.vectorsEqual(this.sampleLastPos, position, 0.0001)) {
      this.grid.init();

      this.nrpFound = this.doQuery(
        position,
        this.sampleNrp,
        KDTree.KD_MAX_RADIUS,
        PhotonFlags.NO_IMPSAMP_PHOTON
      );

      const pr = [0.0];
      const ps = [0.0];

      for (let i = 0; i < this.nrpFound; i++) {
        this.photons[i]!.findRS(pr, ps, coord, flag, n, epsilon);

        const color = this.photons[i]!.power();
        this.grid.add(pr[0]!, ps[0]!, color.average() / this.nrPhotons);
      }

      this.grid.EnsureNonZeroEntries();
      this.sampleLastPos = position;
    }

    const probabilityDensityFunction = [0.0];
    this.grid.sample(r, s, probabilityDensityFunction, epsilon);

    return probabilityDensityFunction[0]!;
  }

  public Balance(): void {
    this.kdtree.balance();
  }

  public checkNBalance(): void {
    if ((!this.balanced) && (this.balancingEnabled || this.irradiancePrecomputationEnabled)) {
      this.Balance();
      this.balanced = true;
    }
  }

  public doBalancing(state: boolean): void {
    this.balancingEnabled = state;
  }
}
