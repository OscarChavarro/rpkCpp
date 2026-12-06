#include "app/options/BatchOptions.h"

BatchOptions::BatchOptions() {
    iterations = 1;
    radianceImageFileNameFormat = "";
    radianceModelFileNameFormat = "";
    saveModulo = 10;
    saveLastOnly = false;
    raytracingImageFileName = "";
    timings = false;
}

BatchOptions::~BatchOptions() {
}
