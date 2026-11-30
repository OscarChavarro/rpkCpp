import { ArrayList } from "vitral/dist/java/util/ArrayList";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { XxdfComponentFlag } from "../../material/XxdfComponentFlag";
import { PatchVisitor } from "../../numericalAnalysis/PatchVisitor";
import { Patch } from "../../environment/geometry/elements/Patch";
import { LightInfo } from "./LightInfo";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";

export class LightList {
  // Lights in insertion order (the order in which they are sampled)
  private lights: LightInfo[];
  private totalFlux: number;
  private totalImp: number;
  private includeVirtual: boolean;
  private lightCount: number;

  private lastPoint: Vector3Dd;
  private lastNormal: Vector3Dd;

  public constructor(list: ArrayList<Patch>, includeVirtualPatches = false) {
    this.lights = [];
    this.totalFlux = 0.0;
    this.lightCount = 0;
    this.includeVirtual = includeVirtualPatches;
    this.totalImp = 0.0;

    this.lastPoint = new Vector3Dd();
    this.lastNormal = new Vector3Dd();

    for (let i = 0; list !== null && i < list.size(); i++) {
      const light = list.get(i)!;
      const hasEdf = light.material !== null && light.material.getEdf() !== null;
      if ((!light.hasZeroVertices() || this.includeVirtual) && hasEdf) {
        const info = new LightInfo();
        info.light = light;

        if (light.hasZeroVertices()) {
          let e = new ColorRgbMutable();
          if (light.material === null || light.material.getEdf() === null) {
            e.clear();
          }
          else {
            e = light.material.getEdf()!.phongEmittance(null, XxdfComponentFlag.DIFFUSE_COMPONENT);
          }
          info.emittedFlux = e.average();
        }
        else {
          const lightColor = PatchVisitor.averageEmittance(light, XxdfComponentFlag.DIFFUSE_COMPONENT);
          info.emittedFlux = lightColor.average() * light.getArea();
        }

        this.totalFlux += info.emittedFlux;
        this.lightCount++;
        this.lights.push(info);
      }
    }
  }

  public size(): number {
    return this.lights.length;
  }

  public lightAt(index: number): Patch | null {
    return this.lights[index]!.light;
  }

  /**
  Index of the first light at or after `from` that the sampling routines
  consider (virtual lights only when they are included), or size() when none
  */
  public nextSampledIndex(from: number): number {
    const count = this.lights.length;
    let index = from;
    while (index < count && this.lights[index]!.light!.hasZeroVertices() && !this.includeVirtual) {
      index++;
    }
    return index;
  }

  public sample(x1: number[], pdf: number[] | null): Patch | null {
    const count = this.lights.length;
    let rnd = x1[0]! * this.totalFlux;
    let currentSum: number;

    let index = this.nextSampledIndex(0);
    if (index >= count) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CLightList::sample", "No lights available");
      return null;
    }
    let info = this.lights[index]!;

    currentSum = info.emittedFlux;

    while (rnd > currentSum) {
      const lastInfo = info;
      index = this.nextSampledIndex(index + 1);

      if (index < count) {
        info = this.lights[index]!;
        currentSum += info.emittedFlux;
      }
      else {
        info = lastInfo;
        rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
      }
    }

    x1[0] = (x1[0]! - ((currentSum - info.emittedFlux) / this.totalFlux))
      / (info.emittedFlux / this.totalFlux);
    if (pdf !== null && pdf.length > 0) {
      pdf[0] = info.emittedFlux / this.totalFlux;
    }
    return info.light;
  }

  private evalPdfVirtual(light: Patch, point: Vector3Dd): number {
    void point;
    let probabilityDensityFunction: number;

    const all = XxdfComponentFlag.DIFFUSE_COMPONENT | XxdfComponentFlag.GLOSSY_COMPONENT | XxdfComponentFlag.SPECULAR_COMPONENT;

    let e: ColorRgbMutable;

    if (light.material === null || light.material.getEdf() === null) {
      e = new ColorRgbMutable();
      e.clear();
    }
    else {
      e = light.material.getEdf()!.phongEmittance(null, all);
    }
    probabilityDensityFunction = e.average() / this.totalFlux;

    return probabilityDensityFunction;
  }

  private evalPdfReal(light: Patch, point: Vector3Dd): number {
    void point;
    const color = PatchVisitor.averageEmittance(light, XxdfComponentFlag.DIFFUSE_COMPONENT);

    return color.average() * light.getArea() / this.totalFlux;
  }

  public evalPdf(light: Patch, point: Vector3Dd, epsilon: number): number {
    if (this.totalFlux < epsilon) {
      return 0.0;
    }
    if (light.hasZeroVertices()) {
      return this.evalPdfVirtual(light, point);
    }
    return this.evalPdfReal(light, point);
  }

  public static computeOneLightImportanceVirtual(
    light: Patch,
    point: Vector3Dd,
    normal: Vector3Dd,
    emittedFlux: number
  ): number {
    void point;
    void normal;
    void emittedFlux;
    const all = XxdfComponentFlag.DIFFUSE_COMPONENT | XxdfComponentFlag.GLOSSY_COMPONENT | XxdfComponentFlag.SPECULAR_COMPONENT;

    let e: ColorRgbMutable;

    if (light.material === null || light.material.getEdf() === null) {
      e = new ColorRgbMutable();
      e.clear();
    }
    else {
      e = light.material.getEdf()!.phongEmittance(null, all);
    }
    return e.average();
  }

  public static computeOneLightImportanceReal(
    light: Patch,
    point: Vector3Dd,
    normal: Vector3Dd,
    emittedFlux: number
  ): number {
    let tried = 0;
    let done = false;
    let contribution = 0.0;
    let lightPoint = new Vector3Dd();
    let lightNormal = new Vector3Dd();
    let dir = new Vector3Dd();

    while (!done && tried <= light.numberOfVertices) {
      if (tried === 0) {
        lightPoint = light.midPoint();
        lightNormal = light.getNormal();
      }
      else {
        lightPoint = light.vertex[tried - 1]!.point;
        if (light.vertex[tried - 1]!.normal !== null) {
          lightNormal = light.vertex[tried - 1]!.normal as Vector3Dd;
        }
        else {
          lightNormal = light.getNormal();
        }
      }

      const copy = new Vector3Dd(point.x(), point.y(), point.z());

      dir = lightPoint.subtract(copy);
      const dist2 = dir.lengthSquared();

      const cosRayLight = -dir.dotProduct(lightNormal);
      const cosRayPatch = dir.dotProduct(normal);

      if (cosRayLight > 0 && cosRayPatch > 0) {
        contribution = cosRayPatch * cosRayLight * emittedFlux / (globalThis.Math.PI * dist2);
        done = true;
      }

      tried++;
    }

    return contribution;
  }

  public static computeOneLightImportance(
    light: Patch,
    point: Vector3Dd,
    normal: Vector3Dd,
    emittedFlux: number
  ): number {
    if (light.hasZeroVertices()) {
      return LightList.computeOneLightImportanceVirtual(light, point, normal, emittedFlux);
    }
    return LightList.computeOneLightImportanceReal(light, point, normal, emittedFlux);
  }

  public computeLightImportance(point: Vector3Dd, normal: Vector3Dd, epsilon: number): void {
    if (Numeric.vectorsEqual(point, this.lastPoint, epsilon)
      && Numeric.vectorsEqual(normal, this.lastNormal, epsilon)) {
      return;
    }

    const count = this.lights.length;

    this.totalImp = 0.0;

    for (let index = this.nextSampledIndex(0); index < count; index = this.nextSampledIndex(index + 1)) {
      const info = this.lights[index]!;
      const imp = LightList.computeOneLightImportance(info.light as Patch, point, normal, info.emittedFlux);
      this.totalImp += imp;
      info.importance = imp;
    }

    this.lastPoint = point;
    this.lastNormal = normal;
  }

  public sampleImportant(point: Vector3Dd, normal: Vector3Dd, x1: number[], pdf: number[] | null, epsilon: number): Patch | null {
    this.computeLightImportance(point, normal, epsilon);

    if (this.totalImp === 0) {
      return this.sample(x1, pdf);
    }

    const count = this.lights.length;
    let rnd = x1[0]! * this.totalImp;

    let index = this.nextSampledIndex(0);
    if (index >= count) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CLightList::sample", "No lights available");
      return null;
    }
    let info = this.lights[index]!;

    let currentSum = info.importance;

    while (rnd > currentSum) {
      const lastInfo = info;
      index = this.nextSampledIndex(index + 1);

      if (index < count) {
        info = this.lights[index]!;
        currentSum += info.importance;
      }
      else {
        info = lastInfo;
        rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
      }
    }

    x1[0] = (x1[0]! - ((currentSum - info.importance) / this.totalImp))
      / (info.importance / this.totalImp);
    if (pdf !== null && pdf.length > 0) {
      pdf[0] = info.importance / this.totalImp;
    }
    return info.light;
  }

  public evalPdfImportant(
    light: Patch,
    lightPoint: Vector3Dd,
    litPoint: Vector3Dd,
    normal: Vector3Dd,
    epsilon: number
  ): number {
    void lightPoint;
    this.computeLightImportance(litPoint, normal, epsilon);

    const count = this.lights.length;
    let index = 0;
    while (index < count && this.lights[index]!.light !== light) {
      index++;
    }

    if (index >= count) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CLightList::evalPdfImportant", "Could not find light");
      return 0.0;
    }

    let pdf: number;
    if (this.totalImp < epsilon) {
      pdf = 0.0;
    }
    else {
      pdf = this.lights[index]!.importance / this.totalImp;
    }

    return pdf;
  }
}
