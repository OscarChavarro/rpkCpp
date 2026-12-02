#ifndef __RADIANCE_STATISTICS__
#define __RADIANCE_STATISTICS__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class RadianceStatistics {
  public:
    double totalArea;
    ColorRgb maxSelfEmittedRadiance;
    ColorRgb maxSelfEmittedPower;
    ColorRgb totalEmittedPower;
    ColorRgb estimatedAverageRadiance;
    ColorRgb averageReflectivity;

    RadianceStatistics();
    void reset();
};

#endif
