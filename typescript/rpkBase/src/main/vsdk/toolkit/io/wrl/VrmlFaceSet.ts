import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";

/**
The model saved by VrmlWriter: a list of polygonal faces, each with its own
vertices (not shared with other faces) and a display color per vertex. It knows
nothing about the radiance method that produced it.
TypeScript: the colors are mutable, so the face set keeps copies of them
*/
export class VrmlFaceSet {
  private readonly points: Vector3Dd[]; // Vertex positions, face after face
  private readonly colors: ColorRgbMutable[]; // One display color per vertex position
  private readonly faceSizes: number[]; // Number of vertices of each face

  public constructor() {
    this.points = [];
    this.colors = [];
    this.faceSizes = [];
  }

  public addFace(numberOfVertices: number, facePoints: Vector3Dd[], faceColors: ColorRgbMutable[]): void {
    for (let i = 0; i < numberOfVertices; i++) {
      this.points.push(facePoints[i]!);
      this.colors.push(new ColorRgbMutable(faceColors[i]!));
    }
    this.faceSizes.push(numberOfVertices);
  }

  public getNumberOfFaces(): number {
    return this.faceSizes.length;
  }

  public getFaceSize(face: number): number {
    return this.faceSizes[face]!;
  }

  public getNumberOfVertices(): number {
    return this.points.length;
  }

  public getPoint(vertex: number): Vector3Dd {
    return this.points[vertex]!;
  }

  public getColor(vertex: number): ColorRgbMutable {
    return this.colors[vertex]!;
  }
}
