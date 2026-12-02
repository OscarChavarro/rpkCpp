/**
Specification of the Stored Partial Radiance class
*/

#ifndef __SPAR__
#define __SPAR__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BiPath.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/FlagChain.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/SparPathGroup.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/SparConfig.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/SparList.h"

class Spar {
  protected:
    // Contributions not above this average are taken as zero
    static constexpr double ZERO_EPSILON = 1e-12;

  public:
    ContribHandler *m_contrib;
    SparList *m_sparList;

    Spar();
    virtual ~Spar();

    virtual void init(SparConfig *config, RadianceMethod *radianceMethod);
    virtual void parseAndInit(int group, char *regExp);
    virtual ColorRgb handlePath(SparConfig *config, BiPath *path);

    // Evaluates the radiance function with a certain contrib handler
    ColorRgb evalFunction(const SparConfig *config, ContribHandler *contrib, BiPath *path) const;

    // Returns weight / pdf
    virtual double evalPdfAndWeight(const SparConfig *config, const BiPath *path) const;

    // Replaces the bsdf components of the readout node by the stored radiance
    virtual void getStoredRadiance(const SparConfig *config, SimpleRaytracingPathNode *node) const;
};

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LeSpar.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LDSpar.h"

#endif
