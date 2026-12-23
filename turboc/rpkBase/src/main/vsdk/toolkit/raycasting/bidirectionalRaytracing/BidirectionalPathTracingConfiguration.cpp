
#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingConfiguration.h"

BidirPathTraceConfig::BidirPathTraceConfig():
    baseConfig(),
    eyeConfig(),
    lightConfig(),
    screen(),
    toneMapOptions(),
    fluxToRadFactor(),
    pixelX(),
    pixelY(),
    pdfLNE(),
    dBuffer(),
    dBuffer2(),
    xSample(),
    ySample(),
    eyePath(),
    lightPath(),
    sparConfig(),
    sparList(),
    deStoreHits(),
    ref(),
    dest(),
    ref2(),
    dest2(),
    kernel(),
    scaleSamples()
{}

#endif
