package vsdk.toolkit.io.geometry.mgf;

/**
One component of an MGF material ("rd", "td", "ed", "rs" or "ts"): its
photometric value (a reflectance or transmittance from 0 to 1, or an
emittance in lumens / m^2), the color it was given with, and for "rs" and
"ts" the roughness (0 for the other components). It does not change.
*/
public class MgfMaterialComponent {
    private final double value;
    private final MgfColor color;
    private final double roughness;

    // Zero, of the default color
    public MgfMaterialComponent()
    {
        value = 0.0;
        color = new MgfColor(MgfColor.getDefault());
        roughness = 0.0;
    }

    public MgfMaterialComponent(double inValue, MgfColor inColor, double inRoughness)
    {
        value = inValue;
        color = new MgfColor(inColor);
        roughness = inRoughness;
    }

    public double getValue()
    {
        return value;
    }

    // Not to be changed: a copy of the color given
    public MgfColor getColor()
    {
        return color;
    }

    public double getRoughness()
    {
        return roughness;
    }
}
