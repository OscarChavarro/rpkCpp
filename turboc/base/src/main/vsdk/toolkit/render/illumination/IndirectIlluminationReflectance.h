#ifndef __INDIRECT_ILLUM_REFLECTANCE__
#define __INDIRECT_ILLUM_REFLECTANCE__

/**
Material coefficient that scatters the irradiance of an
`IndirectIlluminationProvider` toward the viewer.
*/
class IndirectIlluminationReflectance { public: enum Value {
    /**
    The RGB ambient coefficient of `SimpleMaterial`, a parameter of the
    classical (heuristic) illumination model only.
    */
    AMBIENT_COEFFICIENT,

    /**
    The diffuse reflectance of the material, modulated by its texture: the
    outgoing diffuse radiosity of a Lambertian surface is the reflectance
    times the irradiance, so the radiance is that over pi.
    */
    DIFFUSE_REFLECTANCE
}; };

#endif
