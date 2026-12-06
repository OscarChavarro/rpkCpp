#ifndef __LE_SPAR__
#define __LE_SPAR__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/Spar.h"

/**
Le Spar: Uses emission ase stored radiance. Allows sampling of
all bidirectional paths
*/
class LeSpar: public Spar{
  public:
    void init(SparConfig *sparConfig, RadianceMethod *radianceMethod);
    ColorRgb handlePath(SparConfig *config, BiPath *path);
    double evalPdfAndWeight(const SparConfig *config, const BiPath *path) const;
    void getStoredRadiance(const SparConfig *config, SimpleRaytracingPathNode *node) const;

};

#endif
