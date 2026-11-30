package vsdk.toolkit.io.context;

import java.util.HashMap;

/**
Named MGF color contexts. The registry holds every named context (created by
create(), dropped by reset() and by destroy()) and the unnamed one;
currentColor points to one of them.
*/
public class ColorRegistryContext {
    private final HashMap<String, ColorContext> namedColors;
    public ColorContext unNamedColorContext;
    public ColorContext currentColor;

    public ColorRegistryContext() {
        namedColors = new HashMap<>();
        unNamedColorContext = new ColorContext();
        currentColor = unNamedColorContext;
        unNamedColorContext.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    }

    public void destroy() {
        unNamedColorContext = null;
        deleteNamedColors();
        currentColor = null;
    }

    private void deleteNamedColors() {
        namedColors.clear();
    }

    /**
    The named context, or null when none has that name
    */
    public ColorContext find(String name) {
        return namedColors.get(name);
    }

    /**
    Creates and registers a new context for a name that find() does not know
    */
    public ColorContext create(String name) {
        ColorContext color = new ColorContext();
        namedColors.put(name, color);
        return color;
    }

    public void reset() {
        unNamedColorContext.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
        currentColor = unNamedColorContext;
        deleteNamedColors();
    }
}
