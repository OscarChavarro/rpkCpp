/**
Stores eyePath and lightPath, lengths and end nodes
*/

#ifndef __BI_PATH__
#define __BI_PATH__

#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracerConfig.h"

class BiPath {
  public:
    SimpleRaytracingPathNode *eyePath;
    SimpleRaytracingPathNode *eyeEndNode;
    int eyeSize;

    SimpleRaytracingPathNode *lightPath;
    SimpleRaytracingPathNode *lightEndNode;
    int lightSize;

    double pdfLNE; // pdf for sampling the light point separately

    Vector3Dd dirEL;
    Vector3Dd dirLE;  // connection dir's

    double geomConnect;

    // Constructor
    BiPath();

    void init();

    // Some interesting methods, only to be called for
    // valid bidirectional paths
    ColorRgb evalRadiance() const;

    // Product of the geometry factors of all nodes and of the connection
    double computeTotalGeomFactor() const;

    // Evaluate accumulated PDF of a bipath (no weighting)
    double evalPdfAcc() const;

    // Evaluate weight/pdf for a bipath, taking into account other pdf's
    // depending on the config (baseConfig).
    double
    evalPdfAndWeight(
        const BidirectionalPathRaytracerConfig *baseConfig,
        double *pPdf = nullptr,
        double *pWeight = nullptr) const;
};

#endif
