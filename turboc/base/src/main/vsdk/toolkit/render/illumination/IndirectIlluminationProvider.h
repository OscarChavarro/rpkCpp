#ifndef __INDIRECT_ILLUM_PROVIDER__
#define __INDIRECT_ILLUM_PROVIDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationReflectance.h"

class IndirectIlluminationQuery;

/**
A scheme of indirect illumination (doc/commonMaterialPlan.md, section 4):
the irradiance that reaches a surface point by ways other than the direct
lights sampled by the shader.

Contract:
- `evaluateIrradiance` is in the units of the emission of the lights of the
  scene, so that the contribution of the scheme to the color is
  `getReflectance()` times it, channel by channel, as the direct terms of
  the CPU shaders and of the GLSL programs;
- `includesDirectDiffuse` tells whether that irradiance already carries the
  direct diffuse transport (i.e. a complete radiosity solution), so that
  the shader must not add its own direct diffuse term: every contribution
  is counted exactly once;
- a provider has no state that changes while rendering, so one provider can
  be read from many threads.
*/
class IndirectIlluminationProvider {
  public:
    virtual ~IndirectIlluminationProvider() {}

    virtual ColorRgb evaluateIrradiance(const IndirectIlluminationQuery& query) const = 0;
    virtual IndirectIlluminationReflectance::Value getReflectance() const = 0;
    virtual BOOLEAN includesDirectDiffuse() const = 0;
    /** Name of the scheme, which is also the name of its GLSL module */
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* getName() const = 0;
    /// OWN (return): new object; the caller deletes it.
    virtual IndirectIlluminationProvider* copy() const = 0;
};

#endif
