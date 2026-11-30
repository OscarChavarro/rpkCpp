package vsdk.toolkit.io.context;

import java.util.HashMap;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
Named MGF vertex contexts. The registry holds every named context (created by
create(), dropped by reset() and by destroy()); find() returns them by name.
The default and unnamed contexts are values of the registry, and currentVertex
points to one of them or to a named context.
*/
public class VertexRegistryContext {
    private final HashMap<String, VertexContext> namedVertices;
    public VertexContext defaultVertexContext;
    public VertexContext unNamedVertexContext;
    public VertexContext currentVertex;

    private static final Vector3Dd ZERO_VECTOR = new Vector3Dd(0.0, 0.0, 0.0);

    public VertexRegistryContext() {
        namedVertices = new HashMap<>();
        defaultVertexContext = new VertexContext(ZERO_VECTOR, ZERO_VECTOR, 0, 1, null);
        unNamedVertexContext = new VertexContext();
        unNamedVertexContext.copy(defaultVertexContext);
        currentVertex = unNamedVertexContext;
    }

    public void destroy() {
        deleteNamedVertices();
        currentVertex = null;
    }

    private void deleteNamedVertices() {
        namedVertices.clear();
    }

    /**
    The named context, or null when none has that name
    */
    public VertexContext find(String name) {
        return namedVertices.get(name);
    }

    /**
    Creates and registers a new context for a name that find() does not know
    */
    public VertexContext create(String name) {
        VertexContext vertex = new VertexContext();
        namedVertices.put(name, vertex);
        return vertex;
    }

    public void reset() {
        unNamedVertexContext.copy(defaultVertexContext);
        currentVertex = unNamedVertexContext;
        deleteNamedVertices();
    }
}
