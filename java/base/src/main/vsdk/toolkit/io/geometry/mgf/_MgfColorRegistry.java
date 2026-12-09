package vsdk.toolkit.io.geometry.mgf;

import java.util.HashMap;

/**
Named MGF colors (the color contexts of "c"). The registry keeps every named
context (created by create(), dropped by reset()) and the unnamed one;
the current context is one of them.
*/
public class _MgfColorRegistry {
    private final HashMap<String, MgfColor> namedColors;
    private final MgfColor unNamedColor;
    private MgfColor currentColor;

    public _MgfColorRegistry()
    {
        namedColors = new HashMap<String, MgfColor>();
        unNamedColor = new MgfColor(MgfColor.getDefault());
        currentColor = unNamedColor;
    }

    // The named context, or null when none has that name
    public MgfColor find(String name)
    {
        return namedColors.get(name);
    }

    // Creates and registers a new context for a name that find() does not know
    public MgfColor create(String name)
    {
        MgfColor color = new MgfColor();
        namedColors.put(name, color);
        return color;
    }

    // The context the color entities change
    public MgfColor getCurrentColor()
    {
        return currentColor;
    }

    public void setCurrent(MgfColor color)
    {
        currentColor = color;
    }

    // The unnamed context, cleared to the default color, becomes the current one
    public void selectUnnamed()
    {
        unNamedColor.assign(MgfColor.getDefault());
        currentColor = unNamedColor;
    }

    public void reset()
    {
        unNamedColor.assign(MgfColor.getDefault());
        currentColor = unNamedColor;
        namedColors.clear();
    }
}
