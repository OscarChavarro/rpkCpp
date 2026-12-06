#ifndef __BATCH_OPTIONS__
#define __BATCH_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

class BatchOptions {
  public:
    int iterations; // Radiance method iterations
    const char *radianceImageFileNameFormat;
    const char *radianceModelFileNameFormat;
    int saveModulo; // Every n-th iteration the image will be saved (the model at every iteration)
    int saveLastOnly; // Image and model saved only after the last iteration (overrides saveModulo)
    const char *raytracingImageFileName;
    int timings;

    BatchOptions();
    virtual ~BatchOptions();
};

#endif
