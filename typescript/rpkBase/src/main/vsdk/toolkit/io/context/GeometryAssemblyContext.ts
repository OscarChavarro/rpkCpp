import type { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";

export class GeometryAssemblyContext {
  public currentVertexName: string; // Empty when there is none
  public currentObjectName: string; // Empty when there is none
  public inSurface: boolean;
  public inComplex: boolean;

  // Receives the vertices, faces, surfaces and objects read (not owned)
  public sceneBuilder: MgfSceneBuilder | null;

  public constructor() {
    this.currentVertexName = "";
    this.currentObjectName = "";
    this.inSurface = false;
    this.inComplex = false;
    this.sceneBuilder = null;
  }
}
