import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Photon } from "./Photon";

// IrrPhoton: photon with extra irradiance info
export class IrrPhoton extends Photon {
  public normal: Vector3Dd;
  public irradiance: ColorRgbMutable;

  public constructor() {
    super();
    this.normal = new Vector3Dd();
    this.irradiance = new ColorRgbMutable();
  }

  public Normal(): Vector3Dd {
    return this.normal;
  }

  public setNormal(normal: Vector3Dd): void {
    this.normal = new Vector3Dd(normal.x(), normal.y(), normal.z());
  }

  public SetIrradiance(irr: ColorRgbMutable): void {
    this.irradiance = new ColorRgbMutable(irr.getRed(), irr.getGreen(), irr.getBlue());
  }

  public copy(photon: Photon): void {
    this.position = new Vector3Dd(photon.pos().x(), photon.pos().y(), photon.pos().z());
    this.photonPower = new ColorRgbMutable(photon.power().getRed(), photon.power().getGreen(), photon.power().getBlue());
    this.photonDirection = new Vector3Dd(photon.dir().x(), photon.dir().y(), photon.dir().z());
  }
}

