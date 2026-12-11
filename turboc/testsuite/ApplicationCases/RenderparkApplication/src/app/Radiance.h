#ifndef __RADIANCE__
#define __RADIANCE__

#include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "app/options/GeneralOptions.h"

class Radiance{
  public:
    /**
    Creates the radiance method of --radiance-method; the stochastic
    relaxation methods set the defaults of their states here
    */
    static RadianceMethod *createRadianceMethod(
        GeneralOptions::RadianceMethodChoice method,
        StochasticRelaxation &stochasticRelaxationState,
        ElementHierarchyState &elementHierarchyState,
        StochasticRadiosityBasisState &stochasticRadiosityBasisState,
        PhotonMapState &photonMapState,
        PhotonMapConfig &photonMapConfig);
    static void setRadianceMethod(RadianceMethod *radianceMethod, Scene *scene, ToneMappingContext *toneMapOptions);
};

#endif
