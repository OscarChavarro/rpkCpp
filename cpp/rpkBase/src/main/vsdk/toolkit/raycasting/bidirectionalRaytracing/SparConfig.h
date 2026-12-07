#ifndef __SPAR_CONFIG__
#define __SPAR_CONFIG__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracerConfig.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class RadianceMethod;
class RendererConfiguration;
class Spar;

// Spar Config stores handy config params
class SparConfig {
  public:
    BidirectionalPathRaytracerConfig *baseConfig;

    // Needed in weighted multi-pass methods
    Spar *leSpar;
    Spar *ldSpar;

    // Needed to read out the radiance stored by the radiance method
    const RadianceMethod *radianceMethod;
    const CameraRaySampler *camera;
    const RendererConfiguration *rendererConfiguration;
    double epsilon;
};

#endif
