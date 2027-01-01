import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { PatchRadiometry } from "../../environment/geometry/elements/PatchRadiometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { WeightedChoice } from "@vitral/base/vsdk/toolkit/render/sampling/WeightedChoice";

export class LightList {
  // Lights in insertion order (the order in which they are sampled). The
  // virtual ones are there only when they are included.
  private readonly lights: ArrayList<Patch>;

  private readonly flux: WeightedChoice; // By emitted flux (L * A * PI)
  private readonly importance: WeightedChoice; // By importance at lastPoint
  private includeVirtual: boolean;
  private lastPoint: Vector3Dd;
  private lastNormal: Vector3Dd;

  public constructor(list: ArrayList<Patch>, includeVirtualPatches = false) {
    this.lights = new ArrayList<Patch>();
    this.flux = new WeightedChoice();
    this.importance = new WeightedChoice();
    this.includeVirtual = includeVirtualPatches;

    this.lastPoint = new Vector3Dd();
    this.lastNormal = new Vector3Dd();

    for (let i = 0; list !== null && i < list.size(); i++) {
      const light = list.get(i)!;
      const hasEdf = light.material !== null && light.material.hasEmission();
      if ((!light.hasZeroVertices() || this.includeVirtual) && hasEdf) {
        // calc emittedFlux
        if (light.hasZeroVertices()) {
          let e = new ColorRgbMutable();
          if (light.material === null || !light.material.hasEmission()) {
            e.clear();
          }
          else {
            e = new ColorRgbMutable(light.material.emittance(ScatteringComponent.DIFFUSE));
          }
          this.flux.add(e.average());
        }
        else {
          const lightColor = PatchRadiometry.averageEmittance(light, ScatteringComponent.DIFFUSE);
          this.flux.add(lightColor.average() * light.getArea());
        }

        this.lights.add(light);
      }
    }
  }

  public size(): number {
    return this.lights.size();
  }

  public lightAt(index: number): Patch {
    return this.lights.get(index);
  }

  /**
  The light that a choice samples; scales x1 back to a random in 0..1
  */
  private sampleFrom(choice: WeightedChoice, x1: number[], pdf: number[]): Patch | null {
    const index = choice.sample(x1, pdf);
    if (index < 0) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CLightList::sample", "No lights available");
      return null;
    }
    return this.lights.get(index);
  }

  public sample(x1: number[], pdf: number[]): Patch | null {
    return this.sampleFrom(this.flux, x1, pdf);
  }

  private evalPdfVirtual(light: Patch, point: Vector3Dd): number {
    void point;
    let probabilityDensityFunction: number;

    const all = ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR;

    let e: ColorRgbMutable;

    if (light.material === null || !light.material.hasEmission()) {
      e = new ColorRgbMutable();
      e.clear();
    }
    else {
      e = new ColorRgbMutable(light.material.emittance(all));
    }
    probabilityDensityFunction = e.average() / this.flux.getTotal();

    return probabilityDensityFunction;
  }

  private evalPdfReal(light: Patch, point: Vector3Dd): number {
    void point;
    const color = PatchRadiometry.averageEmittance(light, ScatteringComponent.DIFFUSE);

    return color.average() * light.getArea() / this.flux.getTotal();
  }

  public evalPdf(light: Patch, point: Vector3Dd, epsilon: number): number {
    if (this.flux.getTotal() < epsilon) {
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
    const all = ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR;

    let e: ColorRgbMutable;

    if (light.material === null || !light.material.hasEmission()) {
      e = new ColorRgbMutable();
      e.clear();
    }
    else {
      e = new ColorRgbMutable(light.material.emittance(all));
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

    this.importance.clear();
    for (let i = 0; i < this.lights.size(); i++) {
      this.importance.add(LightList.computeOneLightImportance(this.lights.get(i), point, normal, this.flux.getWeight(i)));
    }

    this.lastPoint = point;
    this.lastNormal = normal;
  }

  public sampleImportant(point: Vector3Dd, normal: Vector3Dd, x1: number[], pdf: number[], epsilon: number): Patch | null {
    this.computeLightImportance(point, normal, epsilon);

    if (this.importance.getTotal() === 0) {
      // No light is important, but we must return one (->optimize ?)
      return this.sample(x1, pdf);
    }

    return this.sampleFrom(this.importance, x1, pdf);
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

    const count = this.lights.size();
    let index = 0;
    while (index < count && this.lights.get(index) !== light) {
      index++;
    }

    if (index >= count) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "CLightList::evalPdfImportant", "Could not find light");
      return 0.0;
    }

    let pdf: number;
    if (this.importance.getTotal() < epsilon) {
      pdf = 0.0;
    }
    else {
      pdf = this.importance.getWeight(index) / this.importance.getTotal();
    }

    return pdf;
  }
}
