package vsdk.toolkit.io.geometry.mgf;

/**
How the MGF reader turns a scene into builder calls: the settings an
application chooses, not given by the MGF file.
*/
public class MgfReaderConfiguration {
    private static final int DEFAULT_QUARTER_CIRCLE_DIVISIONS = 4;
    private boolean singleSided;
    private int quarterCircleDivisions;
    private String initialMaterialName;
    private boolean initialMaterialSided;
    private boolean strict;

    public MgfReaderConfiguration()
    {
        singleSided = false;
        quarterCircleDivisions = DEFAULT_QUARTER_CIRCLE_DIVISIONS;
        initialMaterialName = "(default)";
        initialMaterialSided = false;
        strict = false;
    }

    public MgfReaderConfiguration(MgfReaderConfiguration other)
    {
        singleSided = other.singleSided;
        quarterCircleDivisions = other.quarterCircleDivisions;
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

    /** Segments of a quarter circle in the tessellation of sph, cyl, cone, ring and torus */
    public int getQuarterCircleDivisions()
    {
        return quarterCircleDivisions;
    }

    public void setQuarterCircleDivisions(int value)
    {
        quarterCircleDivisions = value;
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
