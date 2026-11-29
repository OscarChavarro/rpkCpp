import { Numeric } from "./Numeric";
import { Ray } from "vitral/dist/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { BoundingBoxCoordinateIndex } from "./BoundingBoxCoordinateIndex";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import { Double } from "vitral/dist/java/lang/Double";

type BoundingCoords = [number, number, number, number, number, number];
type CoordIndex = 0 | 1 | 2 | 3 | 4 | 5;

export class BoundingBox {
  private readonly coordinates: BoundingCoords;

  private static setIfLess(a: BoundingCoords, idx: CoordIndex, b: number): void {
    a[idx] = a[idx] < b ? a[idx] : b;
  }

  private static setIfGreater(a: BoundingCoords, idx: CoordIndex, b: number): void {
    a[idx] = a[idx] > b ? a[idx] : b;
  }

  public constructor() {
    this.coordinates = [0, 0, 0, 0, 0, 0];
    this.coordinates[BoundingBoxCoordinateIndex.MIN_X] = Double.MAX_VALUE;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] = Double.MAX_VALUE;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] = Double.MAX_VALUE;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_X] = -Double.MAX_VALUE;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] = -Double.MAX_VALUE;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] = -Double.MAX_VALUE;
  }

  public maxExtent(): number {
    const dx = this.coordinates[BoundingBoxCoordinateIndex.MAX_X] - this.coordinates[BoundingBoxCoordinateIndex.MIN_X];
    const dy = this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] - this.coordinates[BoundingBoxCoordinateIndex.MIN_Y];
    const dz = this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] - this.coordinates[BoundingBoxCoordinateIndex.MIN_Z];
    return dx > dy ? (dx > dz ? dx : dz) : (dy > dz ? dy : dz);
  }

  public outOfBounds(p: Vector3Dd): boolean {
    return p.x() < this.coordinates[BoundingBoxCoordinateIndex.MIN_X] || p.x() > this.coordinates[BoundingBoxCoordinateIndex.MAX_X]
      || p.y() < this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] || p.y() > this.coordinates[BoundingBoxCoordinateIndex.MAX_Y]
      || p.z() < this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] || p.z() > this.coordinates[BoundingBoxCoordinateIndex.MAX_Z];
  }

  public center(): Vector3Dd {
    return new Vector3Dd(
      0.5 * (this.coordinates[BoundingBoxCoordinateIndex.MIN_X] + this.coordinates[BoundingBoxCoordinateIndex.MAX_X]),
      0.5 * (this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] + this.coordinates[BoundingBoxCoordinateIndex.MAX_Y]),
      0.5 * (this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] + this.coordinates[BoundingBoxCoordinateIndex.MAX_Z])
    );
  }

  public setAsUnion(a: BoundingBox, b: BoundingBox): void {
    const aCoords = a.rawCoordinates();
    const bCoords = b.rawCoordinates();
    for (let i = BoundingBoxCoordinateIndex.MIN_X; i <= BoundingBoxCoordinateIndex.MIN_Z; i++) {
      const idx = i as CoordIndex;
      this.coordinates[idx] = aCoords[idx] < bCoords[idx] ? aCoords[idx] : bCoords[idx];
    }

    for (let i = BoundingBoxCoordinateIndex.MAX_X; i <= BoundingBoxCoordinateIndex.MAX_Z; i++) {
      const idx = i as CoordIndex;
      this.coordinates[idx] = aCoords[idx] > bCoords[idx] ? aCoords[idx] : bCoords[idx];
    }
  }

  public disjointToOtherBoundingBox(other: BoundingBox): boolean {
    const otherCoords = other.rawCoordinates();
    return (this.coordinates[BoundingBoxCoordinateIndex.MIN_X] > otherCoords[BoundingBoxCoordinateIndex.MAX_X])
      || (otherCoords[BoundingBoxCoordinateIndex.MIN_X] > this.coordinates[BoundingBoxCoordinateIndex.MAX_X])
      || (this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] > otherCoords[BoundingBoxCoordinateIndex.MAX_Y])
      || (otherCoords[BoundingBoxCoordinateIndex.MIN_Y] > this.coordinates[BoundingBoxCoordinateIndex.MAX_Y])
      || (this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] > otherCoords[BoundingBoxCoordinateIndex.MAX_Z])
      || (otherCoords[BoundingBoxCoordinateIndex.MIN_Z] > this.coordinates[BoundingBoxCoordinateIndex.MAX_Z]);
  }

  public behindPlane(normal: Vector3Dd, distance: number): boolean {
    let p = new Vector3Dd();

    p = p.withX(normal.x() > 0.0 ? this.coordinates[BoundingBoxCoordinateIndex.MAX_X] : this.coordinates[BoundingBoxCoordinateIndex.MIN_X]);
    p = p.withY(normal.y() > 0.0 ? this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] : this.coordinates[BoundingBoxCoordinateIndex.MIN_Y]);
    p = p.withZ(normal.z() > 0.0 ? this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] : this.coordinates[BoundingBoxCoordinateIndex.MIN_Z]);

    return normal.dotProduct(p) + distance <= 0.0;
  }

  /** Sets the six coordinates (minimum x, y, z, maximum x, y, z) as they are */
  public setCoordinates(minX: number, minY: number, minZ: number, maxX: number, maxY: number, maxZ: number): void {
    this.coordinates[BoundingBoxCoordinateIndex.MIN_X] = minX;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] = minY;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] = minZ;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_X] = maxX;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] = maxY;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] = maxZ;
  }

  public copyFrom(other: BoundingBox): void {
    const otherCoords = other.rawCoordinates();
    this.coordinates[BoundingBoxCoordinateIndex.MIN_X] = otherCoords[BoundingBoxCoordinateIndex.MIN_X];
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] = otherCoords[BoundingBoxCoordinateIndex.MIN_Y];
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] = otherCoords[BoundingBoxCoordinateIndex.MIN_Z];
    this.coordinates[BoundingBoxCoordinateIndex.MAX_X] = otherCoords[BoundingBoxCoordinateIndex.MAX_X];
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] = otherCoords[BoundingBoxCoordinateIndex.MAX_Y];
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] = otherCoords[BoundingBoxCoordinateIndex.MAX_Z];
  }

  public enlarge(other: BoundingBox): void {
    const otherCoords = other.rawCoordinates();
    BoundingBox.setIfLess(this.coordinates, BoundingBoxCoordinateIndex.MIN_X, otherCoords[BoundingBoxCoordinateIndex.MIN_X]);
    BoundingBox.setIfLess(this.coordinates, BoundingBoxCoordinateIndex.MIN_Y, otherCoords[BoundingBoxCoordinateIndex.MIN_Y]);
    BoundingBox.setIfLess(this.coordinates, BoundingBoxCoordinateIndex.MIN_Z, otherCoords[BoundingBoxCoordinateIndex.MIN_Z]);
    BoundingBox.setIfGreater(this.coordinates, BoundingBoxCoordinateIndex.MAX_X, otherCoords[BoundingBoxCoordinateIndex.MAX_X]);
    BoundingBox.setIfGreater(this.coordinates, BoundingBoxCoordinateIndex.MAX_Y, otherCoords[BoundingBoxCoordinateIndex.MAX_Y]);
    BoundingBox.setIfGreater(this.coordinates, BoundingBoxCoordinateIndex.MAX_Z, otherCoords[BoundingBoxCoordinateIndex.MAX_Z]);
  }

  public enlargeToIncludePoint(point: Vector3Dd): void {
    BoundingBox.setIfLess(this.coordinates, BoundingBoxCoordinateIndex.MIN_X, point.x());
    BoundingBox.setIfLess(this.coordinates, BoundingBoxCoordinateIndex.MIN_Y, point.y());
    BoundingBox.setIfLess(this.coordinates, BoundingBoxCoordinateIndex.MIN_Z, point.z());
    BoundingBox.setIfGreater(this.coordinates, BoundingBoxCoordinateIndex.MAX_X, point.x());
    BoundingBox.setIfGreater(this.coordinates, BoundingBoxCoordinateIndex.MAX_Y, point.y());
    BoundingBox.setIfGreater(this.coordinates, BoundingBoxCoordinateIndex.MAX_Z, point.z());
  }

  public enlargeTinyBit(): void {
    let dx = (this.coordinates[BoundingBoxCoordinateIndex.MAX_X] - this.coordinates[BoundingBoxCoordinateIndex.MIN_X]) * 1e-4;
    let dy = (this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] - this.coordinates[BoundingBoxCoordinateIndex.MIN_Y]) * 1e-4;
    let dz = (this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] - this.coordinates[BoundingBoxCoordinateIndex.MIN_Z]) * 1e-4;

    if (dx < Numeric.EPSILON) {
      dx = Numeric.EPSILON;
    }
    if (dy < Numeric.EPSILON) {
      dy = Numeric.EPSILON;
    }
    if (dz < Numeric.EPSILON) {
      dz = Numeric.EPSILON;
    }

    this.coordinates[BoundingBoxCoordinateIndex.MIN_X] -= dx;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_X] += dx;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] -= dy;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] += dy;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] -= dz;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] += dz;
  }

  public computeContributionFlags(other: BoundingBox, hasMinMax1: boolean[], hasMinMax2: boolean[]): void {
    const otherCoords = other.rawCoordinates();
    for (let i = BoundingBoxCoordinateIndex.MIN_X; i <= BoundingBoxCoordinateIndex.MIN_Z; i++) {
      const idx = i as CoordIndex;
      if (this.coordinates[idx] < otherCoords[idx]) {
        hasMinMax1[idx] = true;
      }
      else if (!Numeric.doubleEqual(this.coordinates[idx], otherCoords[idx], VSDK.EPSILON)) {
        hasMinMax2[idx] = true;
      }
    }

    for (let i = BoundingBoxCoordinateIndex.MAX_X; i <= BoundingBoxCoordinateIndex.MAX_Z; i++) {
      const idx = i as CoordIndex;
      if (this.coordinates[idx] > otherCoords[idx]) {
        hasMinMax1[idx] = true;
      }
      else if (!Numeric.doubleEqual(this.coordinates[idx], otherCoords[idx], VSDK.EPSILON)) {
        hasMinMax2[idx] = true;
      }
    }
  }

  public dx(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MAX_X] - this.coordinates[BoundingBoxCoordinateIndex.MIN_X];
  }

  public dy(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] - this.coordinates[BoundingBoxCoordinateIndex.MIN_Y];
  }

  public dz(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] - this.coordinates[BoundingBoxCoordinateIndex.MIN_Z];
  }

  public voxelSize(nx: number, ny: number, nz: number): Vector3Dd {
    return new Vector3Dd(
      this.dx() / nx,
      this.dy() / ny,
      this.dz() / nz
    );
  }

  public enlargeByFactor(factor: number): void {
    let fdx = this.dx() * factor;
    let fdy = this.dy() * factor;
    let fdz = this.dz() * factor;

    if (fdx < Numeric.EPSILON) {
      fdx = Numeric.EPSILON;
    }
    if (fdy < Numeric.EPSILON) {
      fdy = Numeric.EPSILON;
    }
    if (fdz < Numeric.EPSILON) {
      fdz = Numeric.EPSILON;
    }

    this.coordinates[BoundingBoxCoordinateIndex.MIN_X] -= fdx;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_X] += fdx;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Y] -= fdy;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Y] += fdy;
    this.coordinates[BoundingBoxCoordinateIndex.MIN_Z] -= fdz;
    this.coordinates[BoundingBoxCoordinateIndex.MAX_Z] += fdz;
  }

  public minPoint(): Vector3Dd {
    return new Vector3Dd(
      this.coordinates[BoundingBoxCoordinateIndex.MIN_X],
      this.coordinates[BoundingBoxCoordinateIndex.MIN_Y],
      this.coordinates[BoundingBoxCoordinateIndex.MIN_Z]
    );
  }

  public maxPoint(): Vector3Dd {
    return new Vector3Dd(
      this.coordinates[BoundingBoxCoordinateIndex.MAX_X],
      this.coordinates[BoundingBoxCoordinateIndex.MAX_Y],
      this.coordinates[BoundingBoxCoordinateIndex.MAX_Z]
    );
  }

  public minX(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MIN_X];
  }

  public minY(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MIN_Y];
  }

  public minZ(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MIN_Z];
  }

  public maxX(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MAX_X];
  }

  public maxY(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MAX_Y];
  }

  public maxZ(): number {
    return this.coordinates[BoundingBoxCoordinateIndex.MAX_Z];
  }

  public rawCoordinates(): BoundingCoords {
    return this.coordinates;
  }

  public valueAt(idx: number): number {
    switch (idx) {
      case BoundingBoxCoordinateIndex.MIN_X: return this.minX();
      case BoundingBoxCoordinateIndex.MIN_Y: return this.minY();
      case BoundingBoxCoordinateIndex.MIN_Z: return this.minZ();
      case BoundingBoxCoordinateIndex.MAX_X: return this.maxX();
      case BoundingBoxCoordinateIndex.MAX_Y: return this.maxY();
      case BoundingBoxCoordinateIndex.MAX_Z: return this.maxZ();
      default: return 0.0;
    }
  }

  public corners(out: Vector3Dd[]): void {
    const minX = this.coordinates[BoundingBoxCoordinateIndex.MIN_X];
    const minY = this.coordinates[BoundingBoxCoordinateIndex.MIN_Y];
    const minZ = this.coordinates[BoundingBoxCoordinateIndex.MIN_Z];
    const maxX = this.coordinates[BoundingBoxCoordinateIndex.MAX_X];
    const maxY = this.coordinates[BoundingBoxCoordinateIndex.MAX_Y];
    const maxZ = this.coordinates[BoundingBoxCoordinateIndex.MAX_Z];

    out[0] = new Vector3Dd(minX, minY, minZ);
    out[1] = new Vector3Dd(maxX, minY, minZ);
    out[2] = new Vector3Dd(minX, maxY, minZ);
    out[3] = new Vector3Dd(maxX, maxY, minZ);
    out[4] = new Vector3Dd(minX, minY, maxZ);
    out[5] = new Vector3Dd(maxX, minY, maxZ);
    out[6] = new Vector3Dd(minX, maxY, maxZ);
    out[7] = new Vector3Dd(maxX, maxY, maxZ);
  }

  private static clipAxisSlab(
    minimumBound: number,
    maximumBound: number,
    origin: number,
    direction: number,
    toleranceScale: number,
    nearDistance: number[],
    farDistance: number[]
  ): boolean {
    if (direction === 0.0) {
      return !(origin < minimumBound || origin > maximumBound);
    }

    const invDirection = 1.0 / direction;
    let entryDistance = (minimumBound - origin) * invDirection;
    let exitDistance = (maximumBound - origin) * invDirection;
    if (entryDistance > exitDistance) {
      const swapValue = entryDistance;
      entryDistance = exitDistance;
      exitDistance = swapValue;
    }

    if (exitDistance < nearDistance[0]!) {
      return false;
    }
    if (entryDistance > nearDistance[0]!) {
      nearDistance[0] = entryDistance;
    }
    if (exitDistance < farDistance[0]!) {
      farDistance[0] = exitDistance;
    }
    return nearDistance[0]! <= (farDistance[0]! * toleranceScale);
  }

  // Scratch storage reused across bounding box tests on the hot ray
  // intersection paths (single threaded rendering core; the C++ port keeps
  // the equivalents on the stack)
  private static readonly intersectingSegmentScratchNear = [0.0];
  private static readonly intersectingSegmentScratchFar = [0.0];
  private static readonly intersectScratchTMin = [0.0];
  private static readonly intersectScratchTMax = [0.0];

  /**
  Intersects the ray with this bounding box directly (no separate ray-intersection
  box object needed), narrowing [tMin, tMax] to the overlap with the ray segment.
  */
  public intersectingSegment(ray: Ray | null, tMin: number[] | null, tMax: number[] | null): boolean {
    if (ray === null || tMin === null || tMin.length === 0 || tMax === null || tMax.length === 0) {
      return false;
    }

    const minimumDistance = tMin[0]!;
    const maximumDistance = tMax[0]!;
    const nearDistance = BoundingBox.intersectingSegmentScratchNear;
    const farDistance = BoundingBox.intersectingSegmentScratchFar;
    nearDistance[0] = minimumDistance;
    farDistance[0] = maximumDistance;
    const toleranceScale = 1.0 + Numeric.EPSILON;

    if (!BoundingBox.clipAxisSlab(
      this.coordinates[BoundingBoxCoordinateIndex.MIN_X], this.coordinates[BoundingBoxCoordinateIndex.MAX_X],
      ray.getOrigin().x(), ray.getDirection().x(),
      toleranceScale,
      nearDistance, farDistance
    )) {
      return false;
    }
    if (!BoundingBox.clipAxisSlab(
      this.coordinates[BoundingBoxCoordinateIndex.MIN_Y], this.coordinates[BoundingBoxCoordinateIndex.MAX_Y],
      ray.getOrigin().y(), ray.getDirection().y(),
      toleranceScale,
      nearDistance, farDistance
    )) {
      return false;
    }
    if (!BoundingBox.clipAxisSlab(
      this.coordinates[BoundingBoxCoordinateIndex.MIN_Z], this.coordinates[BoundingBoxCoordinateIndex.MAX_Z],
      ray.getOrigin().z(), ray.getDirection().z(),
      toleranceScale,
      nearDistance, farDistance
    )) {
      return false;
    }

    tMin[0] = nearDistance[0]!;
    tMax[0] = farDistance[0]!;

    if (nearDistance[0]! === minimumDistance) {
      return farDistance[0]! < maximumDistance;
    }
    return nearDistance[0]! < maximumDistance;
  }

  public intersect(ray: Ray, minimumDistance: number, maximumDistance: number[] | null): boolean {
    if (maximumDistance === null || maximumDistance.length === 0) {
      return false;
    }

    const tMin = BoundingBox.intersectScratchTMin;
    const tMax = BoundingBox.intersectScratchTMax;
    tMin[0] = minimumDistance;
    tMax[0] = maximumDistance[0]!;
    const hit = this.intersectingSegment(ray, tMin, tMax);
    if (hit) {
      if (tMin[0]! === minimumDistance) {
        if (tMax[0]! < maximumDistance[0]!) {
          maximumDistance[0] = tMax[0]!;
        }
      }
      else if (tMin[0]! < maximumDistance[0]!) {
        maximumDistance[0] = tMin[0]!;
      }
    }
    return hit;
  }
}
