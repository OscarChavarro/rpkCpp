package vsdk.toolkit.environment.geometry.elements;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.PhongMaterial;

/**
Scattered power and emittance of the material of a Patch
*/
public class PatchRadiometry {
    /**
    Scattered power of the patch's material for the requested BSDF components:
    the VITRAL PhongMaterial's integrated reflectance and transmittance, which
    does not vary over the patch (textures are not supported). A patch without
    material scatters nothing.
    */
    public static ColorRgb averageNormalAlbedo(Patch patch, int components) {
        final PhongMaterial material = patch.getMaterial();
        if ( material == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        return material.scatteredPower(components, null);
    }

    /**
    Emittance of the patch's material for the requested components, which does
    not vary over the patch. A patch without material emits nothing.
    */
    public static ColorRgb averageEmittance(Patch patch, int components) {
        final PhongMaterial material = patch.getMaterial();
        if ( material == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        return material.emittance(components);
    }
}
