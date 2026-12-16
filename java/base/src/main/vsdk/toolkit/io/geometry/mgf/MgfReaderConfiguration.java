package vsdk.toolkit.io.geometry.mgf;

/**
How the MGF reader turns a scene into builder calls: the settings an
application chooses, not given by the MGF file.
*/
public class MgfReaderConfiguration {
    private static final int DEFAULT_QUARTER_CIRCLE_DIVS = 4;
    private boolean singleSided;
    private int lightQuarterCircleDivs;
    private int reflectorQuarterCircleDivs;
    private String initialMaterialName;
    private boolean initialMaterialSided;
    private boolean strict;

    public MgfReaderConfiguration()
    {
        singleSided = false;
        lightQuarterCircleDivs = DEFAULT_QUARTER_CIRCLE_DIVS;
        reflectorQuarterCircleDivs = DEFAULT_QUARTER_CIRCLE_DIVS;
        initialMaterialName = "(default)";
        initialMaterialSided = false;
        strict = false;
    }

    public MgfReaderConfiguration(MgfReaderConfiguration other)
    {
        singleSided = other.singleSided;
        lightQuarterCircleDivs = other.lightQuarterCircleDivs;
        reflectorQuarterCircleDivs = other.reflectorQuarterCircleDivs;
        initialMaterialName = other.initialMaterialName;
        initialMaterialSided = other.initialMaterialSided;
        strict = other.strict;
    }

    /** Every material is one-sided, whatever its "sides" says */
    public boolean isSingleSided()
    {
        return singleSided;
    }

    public void setSingleSided(boolean value)
    {
        singleSided = value;
    }

    /** Segments of a quarter circle in the tessellation of sph, cyl, cone,
    ring and torus of an emitting material (a light). When they differ
    from the reflectors' ones the light keeps the power it has with
    those: its emittance is scaled by the area of its faces with the
    reflectors' divisions over the area of its own faces */
    public int getLightQuarterCircleDivs()
    {
        return lightQuarterCircleDivs;
    }

    public void setLightQuarterCircleDivs(int value)
    {
        lightQuarterCircleDivs = value;
    }

    /** Segments of a quarter circle in the tessellation of sph, cyl, cone,
    ring and torus of a material that does not emit (a reflector) */
    public int getReflectorQuarterCircleDivs()
    {
        return reflectorQuarterCircleDivs;
    }

    public void setReflectorQuarterCircleDivs(int value)
    {
        reflectorQuarterCircleDivs = value;
    }

    /** The material of the faces read before any "m" entity */
    public String getInitialMaterialName()
    {
        return initialMaterialName;
    }

    public boolean isInitialMaterialSided()
    {
        return initialMaterialSided;
    }

    public void setInitialMaterial(String name, boolean sided)
    {
        initialMaterialName = name;
        initialMaterialSided = sided;
    }

    /** What the specification forbids and other readers accept is an error,
    not a warning: a "cxy" outside the spectral locus. Off by default */
    public boolean isStrict()
    {
        return strict;
    }

    public void setStrict(boolean value)
    {
        strict = value;
    }
}
