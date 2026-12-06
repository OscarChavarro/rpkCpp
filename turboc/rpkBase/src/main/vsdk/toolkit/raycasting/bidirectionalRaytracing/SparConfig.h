#ifndef __SPAR_CONFIG__
#define __SPAR_CONFIG__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracerConfig.h"

class Camera;
class RadianceMethod;
class RenderOptions;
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
    Camera *camera;
    const RenderOptions *rendererConfiguration;
    double epsilon;
};


#endif
