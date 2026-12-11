#ifndef __PATCH_RADIOMETRY__
#define __PATCH_RADIOMETRY__

#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

class PatchRadiometry {
  public:
    static ColorRgb averageNormalAlbedo(const Patch *patch, int components);
    static ColorRgb averageEmittance(const Patch *patch, int components);
};

#endif
