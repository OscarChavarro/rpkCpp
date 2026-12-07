#ifndef STCHS_RYTRC_CLLBC_DATA
#define STCHS_RYTRC_CLLBC_DATA

#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingConfiguration.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"

class StochasticRaytracerCallbackData {
  public:
    StochRaytrConfig *config;
    RadianceMethod *radianceMethod;
    bool smoothShading;
    StochasticRaytracerCallbackData(StochRaytrConfig *inConfig, RadianceMethod *inRadianceMethod,
                                    bool inSmoothShading);
};

inline
StochasticRaytracerCallbackData::StochasticRaytracerCallbackData(StochRaytrConfig *inConfig, RadianceMethod *inRadianceMethod,
                                    bool inSmoothShading) : config(inConfig), radianceMethod(inRadianceMethod), smoothShading(inSmoothShading) {
}

#endif
