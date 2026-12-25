#ifndef __GALERKIN_INDIRECT_PROVIDER__
#define __GALERKIN_INDIRECT_PROVIDER__

#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"

class GalerkinFaceLocator;
class GalerkinState;

/**
Plugs a hierarchical Galerkin radiosity solution into the indirect
illumination composition of the shaders (IndirectIlluminationProvider).

Where the 1 / pi factor lives. A Lambertian surface of diffuse reflectance
rho that receives the irradiance E leaves with the radiance
L = rho / pi * E. The contract of IndirectIlluminationProvider does not
change for this provider: the contribution to the color is getReflectance()
(DIFFUSE_REFLECTANCE, rho) times evaluateIrradiance, with no pi in the
composition. The factor is applied here instead: evaluateIrradiance returns
E / pi, in the units of radiance of the solver, so that rho times it is
the reflected radiance of the solution. The solver keeps the radiance L of
every element, its self-emitted radiance Ed (the emittance of the face over
pi) and its reflectance, so E / pi = (L - Ed) / rho, channel by channel
(zero where rho is zero, which reflects nothing). When the solver displays
an ambient term, its ambient radiance is added to E / pi, as the solver
adds rho times it to the radiance it displays.

The solution already carries the direct diffuse transport (the light
sources are faces of the solve that emit), so includesDirectDiffuse is
true: the shader must not add its own direct diffuse term. The emission of
the face itself is not included: it is the shader's, as for any material.

The diffuse reflectance the shader uses should be the one the solver had
for the face (GalerkinFaceTable::getRd), otherwise rho times E / pi is not
the radiance of the solution.

The provider reads the element tables of the state: it must not be used
while the solver iterates. It owns neither the state nor the locator.
There is no GLSL counterpart: the scheme is evaluated on the CPU only.
*/
class GalerkinIndirectIlluminationProvider : public IndirectIlluminationProvider {
  private:
    /// BORROW: state of the solver; must outlive this provider; never deleted here.
    const GalerkinState *galerkinStateRef;
    /// BORROW: face locator of the host; must outlive this provider; never deleted here.
    const GalerkinFaceLocator *faceLocatorRef;

    static double irradianceOverPi(double radiance, double emitted, double reflectance);

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inFaceLocatorRef`: kept in attribute `faceLocatorRef` (see its owner); never
    /// deleted here.
    GalerkinIndirectIlluminationProvider(const GalerkinState *inGalerkinStateRef, const GalerkinFaceLocator *inFaceLocatorRef);
    ~GalerkinIndirectIlluminationProvider();

    /** @return E / pi at the point of the query, see the class comment; black off the faces of the solve */
    ColorRgb evaluateIrradiance(const IndirectIlluminationQuery &query) const;
    IndirectIlluminationReflectance::Value getReflectance() const;
    BOOLEAN includesDirectDiffuse() const;
    /// BORROW (return): string constant; never deleted by the caller.
    const char *getName() const;
    /// OWN (return): new object; the caller deletes it.
    IndirectIlluminationProvider *copy() const;
};

#endif
