package vsdk.toolkit.io.geometry.mgf;

/**
A material the MGF reader gives a scene builder: the name of its material
context, the MGF material as the file wrote it (colors, spectra and
efficacies, roughnesses, complex index), and its sides as the reader applies
them (one-sided when the reader makes every surface one-sided). A builder
converts it into its own model, for instance with MgfMaterialConverter.
*/
public class MgfMaterialDefinition {
    private final String name;
    private final MgfMaterial material;
    private final boolean sided;

    public MgfMaterialDefinition(String inName, MgfMaterial inMaterial, boolean inSided)
    {
        name = inName;
        material = new MgfMaterial(inMaterial);
        sided = inSided;
    }

    public String getName()
    {
        return name;
    }

    // Not to be changed: a copy of the material given
    public MgfMaterial getMaterial()
    {
        return material;
    }

    public boolean isSided()
    {
        return sided;
    }
}
