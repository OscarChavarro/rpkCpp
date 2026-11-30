import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Geometry } from "../../skin/Geometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { Vertex } from "../../environment/geometry/elements/Vertex";

export class GeometryAssemblyContext {
  public static readonly MAXIMUM_GEOMETRY_STACK_DEPTH = 100;

  public currentVertexName: string; // Empty when there is none
  public geometryStackHeadIndex: number;
  public geometryStack: Array<Geometry[] | null>;

  public currentPointList: Vector3Dd[] | null;
  public currentNormalList: Vector3Dd[] | null;
  public currentVertexList: Vertex[] | null;
  public currentFaceList: Patch[] | null;
  public currentGeometryList: Geometry[] | null;
  public currentObjectName: string; // Empty when there is none
  public inSurface: boolean;
  public inComplex: boolean;
  public allGeometries: Geometry[] | null;

  public geometries: Geometry[] | null;

  public constructor() {
    this.currentVertexName = "";
    this.geometryStackHeadIndex = 0;
    this.geometryStack = new Array<Geometry[] | null>(GeometryAssemblyContext.MAXIMUM_GEOMETRY_STACK_DEPTH).fill(null);
    this.currentPointList = null;
    this.currentNormalList = null;
    this.currentVertexList = null;
    this.currentFaceList = null;
    this.currentGeometryList = null;
    this.currentObjectName = "";
    this.inSurface = false;
    this.inComplex = false;
    this.allGeometries = [];
    this.geometries = null;
  }

  public destroy(): void {
    this.currentObjectName = "";
    if (this.allGeometries !== null) {
      this.allGeometries.length = 0;
      this.allGeometries = null;
    }
  }
}
