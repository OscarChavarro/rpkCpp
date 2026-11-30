import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { VertexContext } from "./VertexContext";

/**
Named MGF vertex contexts. The registry owns every named context (created by
create(), dropped by reset()); find() returns them by name. The default and
unnamed contexts are values of the registry, and currentVertex points to one
of them or to a named context (it never owns).
*/
export class VertexRegistryContext {
  private namedVertices: Map<string, VertexContext>;
  private ownedVertices: VertexContext[];
  public defaultVertexContext: VertexContext;
  public unNamedVertexContext: VertexContext;
  public currentVertex: VertexContext | null;

  private static readonly ZERO_VECTOR = new Vector3Dd(0.0, 0.0, 0.0);

  public constructor() {
    this.namedVertices = new Map<string, VertexContext>();
    this.ownedVertices = [];
    this.defaultVertexContext = new VertexContext(VertexRegistryContext.ZERO_VECTOR, VertexRegistryContext.ZERO_VECTOR, 0, 1, null);
    this.unNamedVertexContext = new VertexContext();
    this.unNamedVertexContext.copy(this.defaultVertexContext);
    this.currentVertex = this.unNamedVertexContext;
  }

  public destroy(): void {
    this.deleteNamedVertices();
    this.currentVertex = null;
  }

  private deleteNamedVertices(): void {
    this.ownedVertices.length = 0;
    this.namedVertices.clear();
  }

  public find(name: string): VertexContext | null {
    return this.namedVertices.get(name) ?? null;
  }

  public create(name: string): VertexContext {
    const vertex = new VertexContext();
    this.ownedVertices.push(vertex);
    this.namedVertices.set(name, vertex);
    return vertex;
  }

  public reset(): void {
    this.unNamedVertexContext.copy(this.defaultVertexContext);
    this.currentVertex = this.unNamedVertexContext;
    this.deleteNamedVertices();
  }
}
