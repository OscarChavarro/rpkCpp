import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
/**
The real importance map storage
*/

import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { Importon } from "./Importon";
import { IrrPhoton } from "./IrrPhoton";
import { Photon } from "./Photon";
import { PhotonMap } from "./PhotonMap";
import { PhotonMapImportanceOptions } from "./PhotonMapImportanceOptions";
import { PhotonMapState } from "./PhotonMapState";

export class ImportanceMap extends PhotonMap {
  private maxImp: number;
  private avgImp: number;
  private totalMaxDistance: number;
  private preReconPhotons: number;
  private impScalePtr: number[];

  public constructor(photonMapState: PhotonMapState, estimate_nrp: number[], impScalePtr: number[]) {
    super(photonMapState, estimate_nrp, true);
    this.maxImp = 0.0;
    this.avgImp = 0.0;
    this.totalMaxDistance = 0.0;
    this.preReconPhotons = 0;
    this.impScalePtr = impScalePtr;
  }

  public override addPhoton(photon: Photon, normal: Vector3Dd, flags: number): boolean {
    return super.addPhoton(photon, normal, flags);
  }

  public reconstructImportance(pos: Vector3Dd, normal: Vector3Dd): number {
    const maxDistance = this.distances[0]!;
    let result = 0.0;

    for (let i = 0; i < this.nrpFound; i++) {
      const importon = this.photons[i]!;
      const dir = importon.dir();
      const importance = importon.power().getRed();

      const cosTheta = dir.dotProduct(normal);
      if (cosTheta > 0.0) {
        result += importance;
      }
    }

    if (maxDistance < 1e-5) {
      return 0.0;
    }

    const factor = 1.0 / (globalThis.Math.PI * maxDistance * this.totalPaths);
    result *= factor;

    return result;
  }

  public getImpReqDensity(camera: CameraRaySampler, pos: Vector3Dd, normal: Vector3Dd): number {
    let density = this.reconstructImportance(pos, normal);
    density /= camera.getViewPlaneWidth() / camera.getViewportXSize() * (camera.getViewPlaneHeight() / camera.getViewportYSize());
    return density;
  }

  public getRequiredDensity(camera: CameraRaySampler, pos: Vector3Dd, normal: Vector3Dd): number {
    if (this.nrPhotons === 0) {
      return this.photonMapState.constantRD;
    }

    let density: number;

    this.checkNBalance();

    if (this.irradiancePrecomputationEnabled) {
      if (!this.irradianceComputed || (this.preReconPhotons !== this.estimateNrp[0])) {
        this.precomputeIrradiance();
      }

      const photon = this.DoIrradianceQuery(pos, normal, this.totalMaxDistance);

      if (photon !== null) {
        switch (this.photonMapState.importanceOption) {
          case PhotonMapImportanceOptions.USE_IMPORTANCE:
            density = photon.irradiance.getRed();
            density *= this.impScalePtr[0]!;
            break;
          default:
            VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "ImportanceMap::getRequiredDensity", "Unsupported importance option");
            return 0.0;
        }
      }
      else {
        density = 0.0;
      }
    }
    else {
      this.nrpFound = this.doQuery(pos);

      if (this.nrpFound < 3) {
        return 0.0;
      }

      switch (this.photonMapState.importanceOption) {
        case PhotonMapImportanceOptions.USE_IMPORTANCE:
          density = this.getImpReqDensity(camera, pos, normal);
          density *= this.impScalePtr[0]!;
          break;
        default:
          VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "ImportanceMap::getRequiredDensity", "Unsupported importance option");
          return 0.0;
      }
    }

    if (density < this.photonMapState.minimumImpRD) {
      density = this.photonMapState.minimumImpRD;
    }
    return density;
  }

  protected ComputeAllRequiredDensities(
    camera: CameraRaySampler,
    pos: Vector3Dd,
    normal: Vector3Dd,
    imp: number[],
    pot: number[],
    diff: number[]
  ): void {
    this.nrpFound = this.doQuery(pos);
    if (this.nrpFound < 5) {
      imp[0] = 0.0;
      pot[0] = 0.0;
      diff[0] = 0.0;
      return;
    }

    imp[0] = this.getImpReqDensity(camera, pos, normal);
  }

  public override photonPrecomputeIrradiance(camera: CameraRaySampler | null, photon: IrrPhoton): void {
    if (camera === null) {
      return;
    }

    const imp = [0.0];
    const pot = [0.0];
    const diff = [0.0];
    const pos = photon.pos();
    const normal = photon.Normal();

    this.ComputeAllRequiredDensities(camera, pos, normal, imp, pot, diff);

    pot[0] = this.distances[0]!;
    this.totalMaxDistance = globalThis.Math.max(pot[0], this.totalMaxDistance);

    photon.SetIrradiance(new ColorRgbMutable(imp[0]!, imp[0]!, imp[0]!));
    if (imp[0]! > this.maxImp) {
      this.maxImp = imp[0]!;
    }

    this.avgImp += imp[0]!;
  }

  public override precomputeIrradiance(): void {
    process.stderr.write("ImportanceMap::precomputeIrradiance\n");
    this.maxImp = 0.0;
    this.avgImp = 0.0;
    this.preReconPhotons = this.estimateNrp[0]!;
    this.totalMaxDistance = 0.0;
    this.irradianceComputed = false;

    super.precomputeIrradiance();

    if (this.nrPhotons > 0) {
      this.avgImp /= this.nrPhotons;
    }
    if (this.estimateNrp[0]! > 0) {
      this.totalMaxDistance *= 20.0 / this.estimateNrp[0]!;
    }
  }
}
