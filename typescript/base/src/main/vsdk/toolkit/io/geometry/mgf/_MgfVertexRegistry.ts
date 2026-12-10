import { HashMap } from "../../../../../java/util/HashMap.js";
import { _MgfVertexContext } from "./_MgfVertexContext.js";

/**
Named MGF vertex contexts. The registry keeps every named context (created by
create(), dropped by reset()); find() returns them by name. The default and
unnamed contexts are the registry's own, and currentVertex is one of them or
a named context.
*/
export class _MgfVertexRegistry {
    private readonly namedVertices: HashMap<string, _MgfVertexContext>;
    private readonly defaultVertexContext: _MgfVertexContext;
    private readonly unNamedVertexContext: _MgfVertexContext;
    private currentVertex: _MgfVertexContext | null; // null after selecting an undefined name

    public constructor() {
        this.namedVertices = new HashMap<string, _MgfVertexContext>();
        this.defaultVertexContext = _MgfVertexContext.defaultVertex();
        this.unNamedVertexContext = new _MgfVertexContext();
        this.unNamedVertexContext.assign(this.defaultVertexContext);
        this.currentVertex = this.unNamedVertexContext;
    }

    // The named context, or null when none has that name
    public find(name: string): _MgfVertexContext | null {
        return this.namedVertices.get(name) ?? null;
    }

    // Creates and registers a new context for a name that find() does not know
    public create(name: string): _MgfVertexContext {
        const vertex = new _MgfVertexContext();
        this.namedVertices.put(name, vertex);
        return vertex;
    }

    // The context the vertex entities change
    public getCurrentVertex(): _MgfVertexContext | null {
        return this.currentVertex;
    }

    public setCurrent(vertex: _MgfVertexContext | null): void {
        this.currentVertex = vertex;
    }

    // The default vertex: the origin, with no normal
    public getDefaultVertexContext(): _MgfVertexContext {
        return this.defaultVertexContext;
    }

    // The unnamed context, cleared to the default vertex, becomes the current one
    public selectUnnamed(): _MgfVertexContext {
        this.unNamedVertexContext.assign(this.defaultVertexContext);
        this.currentVertex = this.unNamedVertexContext;
        return this.unNamedVertexContext;
    }

    public reset(): void {
        this.unNamedVertexContext.assign(this.defaultVertexContext);
        this.currentVertex = this.unNamedVertexContext;
        this.namedVertices.clear();
    }
}
