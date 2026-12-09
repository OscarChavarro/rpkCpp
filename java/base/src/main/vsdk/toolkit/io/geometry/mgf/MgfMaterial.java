package vsdk.toolkit.io.geometry.mgf;

/**
An MGF material as the file gives it: its five components, its complex
index of refraction ("ir") and its sides ("sides")
*/
public class MgfMaterial {
    private boolean sided; // true if one-sided, false if two-sided
    private double refractionIndexReal;
    private double refractionIndexImaginary;
    // Components do not change: a material shares them with its copies
    private MgfMaterialComponent diffuseReflection;
    private MgfMaterialComponent diffuseTransmission;
    private MgfMaterialComponent diffuseEmission;
    private MgfMaterialComponent specularReflection;
    private MgfMaterialComponent specularTransmission;

    // The default MGF material: a two-sided black absorber with index 1
    public MgfMaterial()
    {
        sided = false;
        refractionIndexReal = 1.0;
        refractionIndexImaginary = 0.0;
        diffuseReflection = new MgfMaterialComponent();
        diffuseTransmission = new MgfMaterialComponent();
        diffuseEmission = new MgfMaterialComponent();
        specularReflection = new MgfMaterialComponent();
        specularTransmission = new MgfMaterialComponent();
    }

    public MgfMaterial(MgfMaterial other)
    {
        sided = other.sided;
        refractionIndexReal = other.refractionIndexReal;
        refractionIndexImaginary = other.refractionIndexImaginary;
        diffuseReflection = other.diffuseReflection;
        diffuseTransmission = other.diffuseTransmission;
        diffuseEmission = other.diffuseEmission;
        specularReflection = other.specularReflection;
        specularTransmission = other.specularTransmission;
    }

    public boolean isSided()
    {
        return sided;
    }

    public void setSided(boolean value)
    {
        sided = value;
    }

    public double getRefractionIndexReal()
    {
        return refractionIndexReal;
    }

    public double getRefractionIndexImaginary()
    {
        return refractionIndexImaginary;
    }

    public void setRefractionIndex(double real, double imaginary)
    {
        refractionIndexReal = real;
        refractionIndexImaginary = imaginary;
    }

    public MgfMaterialComponent getDiffuseReflection()
    {
        return diffuseReflection;
    }

    public void setDiffuseReflection(MgfMaterialComponent value)
    {
        diffuseReflection = value;
    }

    public MgfMaterialComponent getDiffuseTransmission()
    {
        return diffuseTransmission;
    }

    public void setDiffuseTransmission(MgfMaterialComponent value)
    {
        diffuseTransmission = value;
    }

    public MgfMaterialComponent getDiffuseEmission()
    {
        return diffuseEmission;
    }

    public void setDiffuseEmission(MgfMaterialComponent value)
    {
        diffuseEmission = value;
    }

    public MgfMaterialComponent getSpecularReflection()
    {
        return specularReflection;
    }

    public void setSpecularReflection(MgfMaterialComponent value)
    {
        specularReflection = value;
    }

    public MgfMaterialComponent getSpecularTransmission()
    {
        return specularTransmission;
    }

    public void setSpecularTransmission(MgfMaterialComponent value)
    {
        specularTransmission = value;
    }
}
