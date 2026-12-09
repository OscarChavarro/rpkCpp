package vsdk.toolkit.io.geometry.mgf;

import java.util.HashMap;

/**
Named MGF material contexts. The registry keeps every named context (created
by create(), dropped by reset()); the default and unnamed contexts are
the registry's own, and currentMaterialContext is one of them or a named
context.
*/
public class _MgfMaterialRegistry {
    private final HashMap<String, _MgfMaterialContext> namedMaterials;
    private final _MgfMaterialContext defaultMaterialContext;
    private final _MgfMaterialContext unNamedMaterialContext;
    private _MgfMaterialContext currentMaterialContext;

    public _MgfMaterialRegistry()
    {
        namedMaterials = new HashMap<String, _MgfMaterialContext>();
        defaultMaterialContext = new _MgfMaterialContext(new MgfMaterial(), 1);
        unNamedMaterialContext = new _MgfMaterialContext();
        unNamedMaterialContext.assign(defaultMaterialContext);
        currentMaterialContext = unNamedMaterialContext;
    }

    // The named context, or null when none has that name
    public _MgfMaterialContext find(String name)
    {
        return namedMaterials.get(name);
    }

    // Creates and registers a new context for a name that find() does not know
    public _MgfMaterialContext create(String name)
    {
        _MgfMaterialContext material = new _MgfMaterialContext();
        namedMaterials.put(name, material);
        return material;
    }

    // The context the material entities change
    public _MgfMaterialContext getCurrentMaterialContext()
    {
        return currentMaterialContext;
    }

    public void setCurrent(_MgfMaterialContext material)
    {
        currentMaterialContext = material;
    }

    // The default material: a perfect two-sided black absorber
    public _MgfMaterialContext getDefaultMaterialContext()
    {
        return defaultMaterialContext;
    }

    // The unnamed context, cleared to the default material, becomes the current one
    public _MgfMaterialContext selectUnnamed()
    {
        unNamedMaterialContext.assign(defaultMaterialContext);
        currentMaterialContext = unNamedMaterialContext;
        return currentMaterialContext;
    }

    public void reset()
    {
        unNamedMaterialContext.assign(defaultMaterialContext);
        currentMaterialContext = unNamedMaterialContext;
        namedMaterials.clear();
    }
}
