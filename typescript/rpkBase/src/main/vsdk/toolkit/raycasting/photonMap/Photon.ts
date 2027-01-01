import { String as JavaString } from "@vitral/base/java/lang/String";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { CoordinateSystem } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/CoordinateSystem";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

// Non-compact photon representation
export class Photon {
  protected position: Vector3Dd;
  protected photonPower: ColorRgbMutable;
  protected photonDirection: Vector3Dd;

  public constructor();
  public constructor(pos: Vector3Dd, power: ColorRgbMutable, dir: Vector3Dd);
  public constructor(pos?: Vector3Dd, power?: ColorRgbMutable, dir?: Vector3Dd) {
    this.position = pos === undefined ? new Vector3Dd() : new Vector3Dd(pos.x(), pos.y(), pos.z());
    this.photonPower = power === undefined ? new ColorRgbMutable() : new ColorRgbMutable(power.getRed(), power.getGreen(), power.getBlue());
    this.photonDirection = dir === undefined ? new Vector3Dd() : new Vector3Dd(dir.x(), dir.y(), dir.z());
  }

  public pos(): Vector3Dd {
    return this.position;
  }

  public power(): ColorRgbMutable {
    return this.photonPower;
  }

  public addPower(col: ColorRgbMutable): void {
    this.photonPower.add(this.photonPower, col);
  }

  public dir(): Vector3Dd {
    return this.photonDirection;
  }

  public findRS(r: number[], s: number[], coord: CoordinateSystem, flag: number, n: number, epsilon: number): void {
    const phi = [0.0];
    const theta = [0.0];
    coord.rectangularToSphericalCoord(this.photonDirection, phi, theta, epsilon);

    if (flag === ScatteringComponent.REFLECTION_DIFFUSE) {
      s[0] = phi[0]! / (2.0 * globalThis.Math.PI);
      const tmp = globalThis.Math.cos(theta[0]!);
      r[0] = -tmp * tmp + 1.0;
    }
    else if (flag === ScatteringComponent.REFLECTION_GLOSSY) {
      s[0] = phi[0]! / (2.0 * globalThis.Math.PI);
      r[0] = globalThis.Math.pow(globalThis.Math.cos(theta[0]!), n + 1.0);
    }
    else {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "Photon::findRS", JavaString.format("Component %d not implemented yet", flag).toString());
    }
  }
}
