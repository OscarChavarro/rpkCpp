#ifndef __LE_SPAR__
#define __LE_SPAR__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/Spar.h"

/**
Le Spar : Uses emission ase stored radiance. Allows sampling of
all bidirectional paths
*/
class LeSpar final : public Spar {
  public:
    void init(SparConfig *sparConfig, RadianceMethod *radianceMethod) final;
    ColorRgb handlePath(SparConfig *config, BiPath *path) final;
    double evalPdfAndWeight(const SparConfig *config, const BiPath *path) const final;
    void getStoredRadiance(const SparConfig *config, SimpleRaytracingPathNode *node) const final;
};

#endif
