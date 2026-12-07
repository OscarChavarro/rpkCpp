#include "vsdk/toolkit/environment/geometry/elements/PatchVisitor.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"

/**
Scattered power of the patch's material for the requested BSDF components:
the VITRAL PhongMaterial's integrated reflectance and transmittance, which
does not vary over the patch (textures are not supported). A patch without
material scatters nothing.
*/
ColorRgb
PatchVisitor::averageNormalAlbedo(const Patch *patch, const int components) {
    const PhongMaterial *material = patch->getMaterial();
    if ( material == nullptr ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    return material->scatteredPower(components, nullptr);
}

/**
Emittance of the patch's material for the requested components, which does
not vary over the patch. A patch without material emits nothing.
*/
ColorRgb
PatchVisitor::averageEmittance(const Patch *patch, const int components) {
    const PhongMaterial *material = patch->getMaterial();
    if ( material == nullptr ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    return material->emittance(components);
}
