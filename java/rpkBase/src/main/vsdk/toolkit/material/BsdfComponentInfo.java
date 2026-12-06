package vsdk.toolkit.material;

import vsdk.toolkit.environment.material.ScatteringComponent;

/**
Masks of VITRAL's ScatteringComponent that cover the reflection and the
transmission lobe at once, which ScatteringComponent does not name
*/
public final class BsdfComponentInfo {
    public static final int BSDF_DIFFUSE_COMPONENT =
        ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.TRANSMISSION_DIFFUSE;
    public static final int BSDF_GLOSSY_COMPONENT =
        ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.TRANSMISSION_GLOSSY;
    public static final int BSDF_SPECULAR_COMPONENT =
        ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR;
    public static final int BSDF_ALL_COMPONENTS =
        BSDF_DIFFUSE_COMPONENT | BSDF_GLOSSY_COMPONENT | BSDF_SPECULAR_COMPONENT;

    /** Number of components in BSDF_ALL_COMPONENTS: component i has the mask 1 << i */
    public static final int BSDF_COMPONENTS = 2 * ScatteringComponent.COMPONENTS_PER_LOBE;

    private BsdfComponentInfo() {
    }
}
