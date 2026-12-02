#ifndef __BSDF_COMPONENT_INFO__
#define __BSDF_COMPONENT_INFO__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

/**
Masks of VITRAL's ScatteringComponent that cover the reflection and the
transmission lobe at once, which ScatteringComponent does not name
*/
class BsdfComponentInfo final {
  public:
    static constexpr int BSDF_DIFFUSE_COMPONENT =
        ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::TRANSMISSION_DIFFUSE;
    static constexpr int BSDF_GLOSSY_COMPONENT =
        ScatteringComponent::REFLECTION_GLOSSY | ScatteringComponent::TRANSMISSION_GLOSSY;
    static constexpr int BSDF_SPECULAR_COMPONENT =
        ScatteringComponent::REFLECTION_SPECULAR | ScatteringComponent::TRANSMISSION_SPECULAR;
    static constexpr int BSDF_ALL_COMPONENTS =
        BSDF_DIFFUSE_COMPONENT | BSDF_GLOSSY_COMPONENT | BSDF_SPECULAR_COMPONENT;

    /** Number of components in BSDF_ALL_COMPONENTS: component i has the mask 1 << i */
    static constexpr int BSDF_COMPONENTS = 2 * ScatteringComponent::COMPONENTS_PER_LOBE;
};

#endif
