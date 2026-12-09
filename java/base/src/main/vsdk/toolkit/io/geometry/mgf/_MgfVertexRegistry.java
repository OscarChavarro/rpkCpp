package vsdk.toolkit.io.geometry.mgf;

import java.util.HashMap;

/**
Named MGF vertex contexts. The registry keeps every named context (created by
create(), dropped by reset()); find() returns them by name. The default and
unnamed contexts are the registry's own, and currentVertex is one of them or
a named context.
*/
public class _MgfVertexRegistry {
    private final HashMap<String, _MgfVertexContext> namedVertices;
    private final _MgfVertexContext defaultVertexContext;
    private final _MgfVertexContext unNamedVertexContext;
    private _MgfVertexContext currentVertex;

    public _MgfVertexRegistry()
    {
        namedVertices = new HashMap<String, _MgfVertexContext>();
        defaultVertexContext = _MgfVertexContext.defaultVertex();
        unNamedVertexContext = new _MgfVertexContext();
        unNamedVertexContext.assign(defaultVertexContext);
        currentVertex = unNamedVertexContext;
    }

    // The named context, or null when none has that name
    public _MgfVertexContext find(String name)
    {
        return namedVertices.get(name);
    }

    // Creates and registers a new context for a name that find() does not know
    public _MgfVertexContext create(String name)
    {
        _MgfVertexContext vertex = new _MgfVertexContext();
        namedVertices.put(name, vertex);
        return vertex;
    }

    // The context the vertex entities change
    public _MgfVertexContext getCurrentVertex()
    {
        return currentVertex;
    }

    public void setCurrent(_MgfVertexContext vertex)
    {
        currentVertex = vertex;
    }

    // The default vertex: the origin, with no normal
    public _MgfVertexContext getDefaultVertexContext()
    {
        return defaultVertexContext;
    }

    // The unnamed context, cleared to the default vertex, becomes the current one
    public _MgfVertexContext selectUnnamed()
    {
        unNamedVertexContext.assign(defaultVertexContext);
        currentVertex = unNamedVertexContext;
        return currentVertex;
    }

    public void reset()
    {
        unNamedVertexContext.assign(defaultVertexContext);
        currentVertex = unNamedVertexContext;
        namedVertices.clear();
    }
}
