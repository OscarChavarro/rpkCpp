#ifndef __SPAR_CONFIG__
#define __SPAR_CONFIG__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracerConfig.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class RadianceMethod;
class Spar;

// Spar Config stores handy config params
class SparConfig {
  public:
    BidirPathRaytrcCnfg *baseConfig;

    // Needed in weighted multi-pass methods
    Spar *leSpar;
    Spar *ldSpar;

    // Needed to read out the radiance stored by the radiance method
    const RadianceMethod *radianceMethod;
    const CameraRaySampler *camera;
    bool smoothShading;
    double epsilon;
};


#endif
