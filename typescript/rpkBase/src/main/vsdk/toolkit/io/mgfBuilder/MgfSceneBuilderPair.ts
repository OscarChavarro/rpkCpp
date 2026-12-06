import type { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { MgfMaterialDefinition } from "./MgfMaterialDefinition";
import { MgfSceneBuilder } from "./MgfSceneBuilder";

/**
Gives every call to two scene builders, the primary one first. The results
are those of the primary builder, so the reader behaves as with the primary
builder alone. Used to build a scene and write its build file in one read.
Neither builder is owned.
*/
export class MgfSceneBuilderPair extends MgfSceneBuilder {
  private readonly primary: MgfSceneBuilder;
  private readonly secondary: MgfSceneBuilder;

  public constructor(inPrimary: MgfSceneBuilder, inSecondary: MgfSceneBuilder) {
    super();
    this.primary = inPrimary;
    this.secondary = inSecondary;
  }

  public defineMaterial(definition: MgfMaterialDefinition): number {
    const result = this.primary.defineMaterial(definition);
    this.secondary.defineMaterial(definition);
    return result;
  }

  public selectMaterial(materialHandle: number): void {
    this.primary.selectMaterial(materialHandle);
    this.secondary.selectMaterial(materialHandle);
  }

  public beginSurface(): void {
    this.primary.beginSurface();
    this.secondary.beginSurface();
  }

  public endSurface(objectName: string): boolean {
    const result = this.primary.endSurface(objectName);
    this.secondary.endSurface(objectName);
    return result;
  }

  public beginObject(): boolean {
    const result = this.primary.beginObject();
    this.secondary.beginObject();
    return result;
  }

  public endObject(): number {
    const result = this.primary.endObject();
    this.secondary.endObject();
    return result;
  }

  public beginScene(): void {
    this.primary.beginScene();
    this.secondary.beginScene();
  }

  public endScene(): void {
    this.primary.endScene();
    this.secondary.endScene();
  }

  public addVertex(point: Vector3Dd, normal: Vector3Dd | null): number {
    const result = this.primary.addVertex(point, normal);
    this.secondary.addVertex(point, normal);
    return result;
  }

  public addBackVertex(vertexHandle: number): void {
    this.primary.addBackVertex(vertexHandle);
    this.secondary.addBackVertex(vertexHandle);
  }

  public addFace(
    numberOfVertices: number,
    vertexHandles: number[],
    reversed: boolean,
    withBackFace: boolean,
  ): void {
    this.primary.addFace(
      numberOfVertices,
      vertexHandles,
      reversed,
      withBackFace,
    );
    this.secondary.addFace(
      numberOfVertices,
      vertexHandles,
      reversed,
      withBackFace,
    );
  }
}
