import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";

export class VertexContext {
  public p: Vector3Dd;
  public n: Vector3Dd;
  public xid: number;
  public clock: number;
  public vertexHandle: number; // Scene builder vertex last made from this one, -1 when none
  public vertexPoint: Vector3Dd; // Transformed point of that vertex

  public constructor();
  public constructor(inP: Vector3Dd, inN: Vector3Dd, inXid: number, inClock: number, inVertexHandle: number);
  public constructor(inP?: Vector3Dd, inN?: Vector3Dd, inXid?: number, inClock?: number, inVertexHandle?: number) {
    this.p = new Vector3Dd();
    this.n = new Vector3Dd();
    this.xid = 0;
    this.clock = 0;
    this.vertexHandle = -1;
    this.vertexPoint = new Vector3Dd();

    if (inP !== undefined && inN !== undefined && inXid !== undefined && inClock !== undefined) {
      this.p = inP;
      this.n = inN;
      this.xid = inXid;
      this.clock = inClock;
      this.vertexHandle = inVertexHandle ?? -1;
    }
  }

  public copy(source: VertexContext | null): void {
    if (source === null) {
      return;
    }
    this.p = source.p;
    this.n = source.n;
    this.xid = source.xid;
    this.clock = source.clock;
    this.vertexHandle = source.vertexHandle;
    this.vertexPoint = source.vertexPoint;
  }
}
