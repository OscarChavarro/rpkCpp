#ifndef __LD_SPAR__
#define __LD_SPAR__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/Spar.h"

/**
LD Spar : Uses direct diffuse as stored radiance. Allows sampling of
of eye paths. GetDirectRadiance is used as a readout function
*/
class LDSpar final : public Spar {
  public:
    void init(SparConfig *sparConfig, RadianceMethod *radianceMethod) final;
    ColorRgb handlePath(SparConfig *config, BiPath *path) final;
    void getStoredRadiance(const SparConfig *config, SimpleRaytracingPathNode *node) const final;
};

#endif
