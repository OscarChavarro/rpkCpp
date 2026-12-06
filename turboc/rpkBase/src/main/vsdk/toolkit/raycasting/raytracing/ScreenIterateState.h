#ifndef __SCREEN_ITERATE_STATE__
#define __SCREEN_ITERATE_STATE__

#include "vsdk/toolkit/common/VSDK.h"

class ScreenIterateState {
  public:
    long long lastTime;
    double cpuSeconds; // Time spent in the current screen iteration
    long pixelCount; // Pixels computed in the current screen iteration
    unsigned char wakeUp;

    ScreenIterateState();
};

#endif
