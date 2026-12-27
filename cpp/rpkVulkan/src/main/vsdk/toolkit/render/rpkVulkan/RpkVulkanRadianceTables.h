#ifndef __RPK_VULKAN_RADIANCE_TABLES__
#define __RPK_VULKAN_RADIANCE_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
The solution of a radiance method as the shading tables of a shader of
etc/vulkanShaders/renderPark (shadingTables.glsl), for the faces of the face
table of RpkVulkanSceneTables
*/
class RpkVulkanRadianceTables {
  public:
    // RADIANCE_* of shadingTables.glsl
    static const int GALERKIN = 0;
    static const int STOCHASTIC_RELAXATION = 1;
    static const int DISCONTINUITY_MESHING = 2;
    static const int PHOTON_MAP = 3;

    virtual ~RpkVulkanRadianceTables();
    /** RADIANCE_METHOD of the shaders that read these tables */
    virtual int getRadianceMethod() const = 0;
    virtual const java::ArrayList<double> &getNumbers() const = 0;
    virtual const java::ArrayList<int32_t> &getIntegers() const = 0;
    /**
    How many numbers of the light transport of RpkVulkanDevice go after the ones
    of `getNumbers`
    */
    virtual long int getDeviceNumbers() const;
    /** What the tables hold, for the report of an image */
    virtual java::String describe() const = 0;
};

inline long int
RpkVulkanRadianceTables::getDeviceNumbers() const {
    return 0;
}

inline
RpkVulkanRadianceTables::~RpkVulkanRadianceTables() {
}

#endif
