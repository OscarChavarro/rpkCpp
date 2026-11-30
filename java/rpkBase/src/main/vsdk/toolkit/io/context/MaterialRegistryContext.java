package vsdk.toolkit.io.context;

import java.util.HashMap;

/**
Named MGF material contexts. The registry holds every named context (created
by create(), dropped by reset() and by destroy()); the default and unnamed
contexts are values of the registry, and currentMaterialContext points to one
of them or to a named context.
*/
public class MaterialRegistryContext {
    private final HashMap<String, MaterialContext> namedMaterials;
    public MaterialContext defaultMaterialContext;
    public MaterialContext unNamedMaterialContext;
    public MaterialContext currentMaterialContext;

    public MaterialRegistryContext() {
        namedMaterials = new HashMap<>();
        defaultMaterialContext = MaterialRegistryContext.createDefaultMgfMaterialContext();
        unNamedMaterialContext = MaterialRegistryContext.createDefaultMgfMaterialContext();
        unNamedMaterialContext.copy(defaultMaterialContext);
        currentMaterialContext = unNamedMaterialContext;
    }

    public void destroy() {
        deleteNamedMaterials();
        currentMaterialContext = null;
    }

    private void deleteNamedMaterials() {
        namedMaterials.clear();
    }

    /**
    The named context, or null when none has that name
    */
    public MaterialContext find(String name) {
        return namedMaterials.get(name);
    }

    /**
    Creates and registers a new context for a name that find() does not know
    */
    public MaterialContext create(String name) {
        MaterialContext material = new MaterialContext();
        namedMaterials.put(name, material);
        return material;
    }

    public void reset() {
        unNamedMaterialContext.copy(defaultMaterialContext);
        currentMaterialContext = unNamedMaterialContext;
        deleteNamedMaterials();
    }

    private static MaterialContext createDefaultMgfMaterialContext() {
        MaterialContext materialContext = new MaterialContext();
        materialContext.clock = 1;
        materialContext.sided = false;
        materialContext.nr = 1.0;
        materialContext.ni = 0.0;
        materialContext.rd = 0.0;
        materialContext.rd_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
        materialContext.td = 0.0;
        materialContext.td_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
        materialContext.ed = 0.0;
        materialContext.ed_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
        materialContext.rs = 0.0;
        materialContext.rs_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
        materialContext.rs_a = 0.0;
        materialContext.ts = 0.0;
        materialContext.ts_c.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
        materialContext.ts_a = 0.0;
        return materialContext;
    }
}
