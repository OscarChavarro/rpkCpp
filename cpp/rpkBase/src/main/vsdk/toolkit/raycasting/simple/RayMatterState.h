#ifndef __RAY_MATTER_STATE__
#define __RAY_MATTER_STATE__

#include "vsdk/toolkit/raycasting/simple/RayMatterFilterType.h"

class RayMatterState {
  public:
    RayMatterState();

    int samplesPerPixel; // Pixel sampling
    RayMatterFilterType filter; // Pixel filter
};

inline
RayMatterState::RayMatterState() : samplesPerPixel(8), filter(TENT_FILTER) {

}

#endif
