#ifndef __PATCH_VISITOR__
#define __PATCH_VISITOR__

#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

class PatchVisitor {
  public:
    static ColorRgb averageNormalAlbedo(const Patch *patch, int components);
    static ColorRgb averageEmittance(const Patch *patch, int components);
};

#endif
