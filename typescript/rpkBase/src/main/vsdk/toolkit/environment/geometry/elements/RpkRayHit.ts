import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { CoordinateSystem } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/CoordinateSystem";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { SurfaceShadingPoint } from "@vitral/base/vsdk/toolkit/environment/material/SurfaceShadingPoint";
import { RayHitFlag } from "./RayHitFlag";
import type { Patch } from "./Patch";

export class RpkRayHit {
  // Immutable constants shared by every hit (TypeScript only: they spare an
  // allocation per initialised hit)
  private static readonly ZERO_VECTOR = new Vector3Dd(0.0, 0.0, 0.0);

  private point: Vector3Dd;
  private patch: Patch | null;
  private geometricNormal: Vector3Dd;
  private material: PhongMaterial | null;
  private shadingFrame: CoordinateSystem;
  private uvParameters: Vector2Dd;
  private flags: number;

  public constructor() {
    this.point = new Vector3Dd();
    this.patch = null;
    this.geometricNormal = new Vector3Dd();
    this.material = null;
    this.shadingFrame = new CoordinateSystem();
    this.uvParameters = new Vector2Dd();
    this.flags = 0;
  }

  private hitInitialised(): boolean {
    return (((this.flags & RayHitFlag.PATCH) !== 0) || ((this.flags & RayHitFlag.GEOMETRY) !== 0))
      && ((this.flags & RayHitFlag.POINT) !== 0)
      && ((this.flags & RayHitFlag.GEOMETRIC_NORMAL) !== 0)
      && ((this.flags & RayHitFlag.MATERIAL) !== 0)
      && ((this.flags & RayHitFlag.DISTANCE) !== 0);
  }

  private computeUv(inUv: Vector2Dd): boolean {
    if ((this.flags & RayHitFlag.UV) !== 0) {
      inUv.setX(this.uvParameters.x());
      inUv.setY(this.uvParameters.y());
      return true;
    }

    if (((this.flags & RayHitFlag.PATCH) !== 0) && ((this.flags & RayHitFlag.POINT) !== 0) && this.patch !== null) {
      const u = [0.0];
      const v = [0.0];
      this.patch.uv(this.point, u, v);
      this.uvParameters.setX(u[0] ?? 0.0);
      this.uvParameters.setY(v[0] ?? 0.0);
      inUv.setX(this.uvParameters.x());
      inUv.setY(this.uvParameters.y());
      this.flags |= RayHitFlag.UV;
      return true;
    }

    return false;
  }

  /**
  @param inX, inY, inZ one-element holders (C++ `Vector3Dd *`), or null
  */
  private pointShadingFrame(inX: Vector3Dd[] | null, inY: Vector3Dd[] | null, inZ: Vector3Dd[] | null, epsilon: number): boolean {
    if (!this.hitInitialised()) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "pointShadingFrame", "uninitialised hit structure");
      return false;
    }

    if (!this.computeUv(this.uvParameters) || this.patch === null) {
      return false;
    }

    const x = inX !== null ? inX : [new Vector3Dd()];
    const y = inY !== null ? inY : [new Vector3Dd()];
    const z = inZ !== null ? inZ : [new Vector3Dd()];
    this.patch.interpolatedFrameAtUv(this.uvParameters.x(), this.uvParameters.y(), x, y, z, epsilon);
    return true;
  }

  public init(
    inPatch: Patch | null,
    inPoint: Vector3Dd | null,
    inGeometryNormal: Vector3Dd | null,
    inMaterial: PhongMaterial | null
  ): boolean {
    this.flags = 0;
    this.patch = inPatch;
    if (inPatch !== null) {
      this.flags |= RayHitFlag.PATCH;
    }

    if (inPoint !== null) {
      this.point = inPoint;
      this.flags |= RayHitFlag.POINT;
    }

    if (inGeometryNormal !== null) {
      this.geometricNormal = inGeometryNormal;
      this.flags |= RayHitFlag.GEOMETRIC_NORMAL;
    }

    this.material = inMaterial;
    this.flags |= RayHitFlag.MATERIAL;
    this.flags |= RayHitFlag.DISTANCE;

    const localNormal = RpkRayHit.ZERO_VECTOR;
    this.shadingFrame.setXAxis(localNormal);
    this.shadingFrame.setYAxis(localNormal);
    this.shadingFrame.setZAxis(localNormal);
    this.uvParameters.setX(0.0);
    this.uvParameters.setY(0.0);

    return this.hitInitialised();
  }

  /**
  @param inNormal one-element holder (C++ `Vector3Dd *`)
  */
  public shadingNormal(inNormal: Vector3Dd[], epsilon: number): boolean {
    if (((this.flags & RayHitFlag.SHADING_FRAME) !== 0) || ((this.flags & RayHitFlag.NORMAL) !== 0)) {
      inNormal[0] = this.shadingFrame.getZAxis();
      return true;
    }

    const localNormal = [this.shadingFrame.getZAxis()];
    if (!this.pointShadingFrame(null, null, localNormal, epsilon)) {
      return false;
    }

    this.flags |= RayHitFlag.NORMAL;
    this.shadingFrame.setZAxis(localNormal[0]!);
    inNormal[0] = this.shadingFrame.getZAxis();
    return true;
  }

  public setShadingFrame(frame: CoordinateSystem, epsilon: number): boolean;
  public setShadingFrame(inX: Vector3Dd, inY: Vector3Dd, inZ: Vector3Dd): void;
  public setShadingFrame(
    frameOrX: CoordinateSystem | Vector3Dd,
    inYOrEpsilon: Vector3Dd | number,
    inZ?: Vector3Dd
  ): boolean | void {
    if (frameOrX instanceof CoordinateSystem) {
      const frame = frameOrX;
      if ((this.flags & RayHitFlag.SHADING_FRAME) !== 0) {
        frame.setXAxis(this.shadingFrame.getXAxis());
        frame.setYAxis(this.shadingFrame.getYAxis());
        frame.setZAxis(this.shadingFrame.getZAxis());
        return true;
      }

      const shadingX = [this.shadingFrame.getXAxis()];
      const shadingY = [this.shadingFrame.getYAxis()];
      const shadingZ = [this.shadingFrame.getZAxis()];

      if (!this.pointShadingFrame(shadingX, shadingY, shadingZ, inYOrEpsilon as number)) {
        return false;
      }

      this.shadingFrame.setXAxis(shadingX[0]!);
      this.shadingFrame.setYAxis(shadingY[0]!);
      this.shadingFrame.setZAxis(shadingZ[0]!);
      this.flags |= RayHitFlag.SHADING_FRAME | RayHitFlag.NORMAL;

      frame.setXAxis(this.shadingFrame.getXAxis());
      frame.setYAxis(this.shadingFrame.getYAxis());
      frame.setZAxis(this.shadingFrame.getZAxis());
      return true;
    }

    this.shadingFrame.setXAxis(frameOrX);
    this.shadingFrame.setYAxis(inYOrEpsilon as Vector3Dd);
    this.shadingFrame.setZAxis(inZ as Vector3Dd);
    return;
  }

  public getPatch(): Patch | null {
    return this.patch;
  }

  public setPatch(inPatch: Patch | null): void {
    this.patch = inPatch;
  }

  public getPoint(): Vector3Dd {
    return this.point;
  }

  public setPoint(position: Vector3Dd): void {
    this.point = position;
  }

  public setGeometricNormal(inNormal: Vector3Dd): void {
    this.geometricNormal = inNormal;
  }

  public setMaterial(inMaterial: PhongMaterial | null): void {
    this.material = inMaterial;
  }

  public getUvParameters(): Vector2Dd {
    return this.uvParameters;
  }

  public setUv(inUv: Vector2Dd): void;
  public setUv(inU: number, inV: number): void;
  /**
  Sets the (u,v) parameters of the hit and marks them as known. Everything
  derived from (u,v) and cached in the record, the interpolated shading normal
  and frame, is invalidated, so that a record
  reused for several samples on one patch evaluates each sample at its own
  (u,v) and not at the first one.
  */
  public setUv(inUvOrU: Vector2Dd | number, inV?: number): void {
    if (inUvOrU instanceof Vector2Dd) {
      this.setUv(inUvOrU.x(), inUvOrU.y());
      return;
    }

    this.uvParameters.setX(inUvOrU);
    this.uvParameters.setY(inV as number);
    this.flags = (this.flags | RayHitFlag.UV)
      & ~(RayHitFlag.NORMAL | RayHitFlag.SHADING_FRAME);
  }

  public getFlags(): number {
    return this.flags;
  }

  public setFlags(inFlags: number): void {
    this.flags = inFlags;
  }

  public getNormal(): Vector3Dd {
    return this.shadingFrame.getZAxis();
  }

  public setNormal(n: Vector3Dd): void {
    this.shadingFrame.setZAxis(n);
  }

  public getShadingFrame(): CoordinateSystem {
    return this.shadingFrame;
  }

  public getMaterial(): PhongMaterial | null {
    return this.material;
  }

  public getGeometricNormal(): Vector3Dd {
    return this.geometricNormal;
  }

  /**
  Plain member-wise copy, equivalent to the C++ port's structure assignment
  (*hitStore = hit). Fields not marked as filled in by the flags are copied
  as-is and remain meaningless, just as in the C++ version; readers must
  check the flags (or use the shadingNormal accessor, which
  compute missing data on demand).
  */
  public copyFrom(other: RpkRayHit | null): void {
    if (other === null) {
      return;
    }

    this.point = other.point;
    this.patch = other.patch;
    this.geometricNormal = other.geometricNormal;
    this.material = other.material;
    this.shadingFrame.setXAxis(other.shadingFrame.getXAxis());
    this.shadingFrame.setYAxis(other.shadingFrame.getYAxis());
    this.shadingFrame.setZAxis(other.shadingFrame.getZAxis());
    this.uvParameters.setX(other.uvParameters.x());
    this.uvParameters.setY(other.uvParameters.y());
    this.flags = other.flags;
  }

  /**
  The shading normal of the hit, as the VITRAL material reads it (no texture
  coordinate: textures are not supported); ok (when not null) tells whether the shading normal
  could be determined ((0, 0, 1) replaces it otherwise)
  */
  public shadingPoint(ok: boolean[] | null, epsilon: number): SurfaceShadingPoint {
    const normal = [new Vector3Dd()];

    const normalKnown = this.shadingNormal(normal, epsilon);
    if (!normalKnown) {
      normal[0] = new Vector3Dd(0.0, 0.0, 1.0);
    }

    if (ok !== null) {
      ok[0] = normalKnown;
    }

    return new SurfaceShadingPoint(normal[0]!, normalKnown, new Vector3Dd(0.0, 0.0, 0.0), false);
  }
}
