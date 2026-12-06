package vsdk.toolkit.io.mgfBuilder;

import vsdk.toolkit.environment.material.PhongLobe;

/**
A material as the MGF reader converts it: emission, reflection and
transmission lobes (null for an absent one) in the RGB color space of the
reader, the refraction index of the transmission and whether the material is
two-sided (false) or one-sided (true). The definition owns its lobes; a scene
builder copies what it keeps.
*/
public final class MgfMaterialDefinition {
    private final String name;
    private final PhongLobe emission;
    private final PhongLobe reflection;
    private final PhongLobe transmission;
    private final double refractionIndexReal;
    private final double refractionIndexImaginary;
    private final boolean sided;

    // Adopts the lobes
    public MgfMaterialDefinition(
        String inName,
        PhongLobe inEmission,
        PhongLobe inReflection,
        PhongLobe inTransmission,
        double inRefractionIndexReal,
        double inRefractionIndexImaginary,
        boolean inSided) {
        name = inName;
        emission = inEmission;
        reflection = inReflection;
        transmission = inTransmission;
        refractionIndexReal = inRefractionIndexReal;
        refractionIndexImaginary = inRefractionIndexImaginary;
        sided = inSided;
    }

    public String getName() {
        return name;
    }

    public PhongLobe getEmission() {
        return emission;
    }

    public PhongLobe getReflection() {
        return reflection;
    }

    public PhongLobe getTransmission() {
        return transmission;
    }

    public double getRefractionIndexReal() {
        return refractionIndexReal;
    }

    public double getRefractionIndexImaginary() {
        return refractionIndexImaginary;
    }

    public boolean isSided() {
        return sided;
    }
}
