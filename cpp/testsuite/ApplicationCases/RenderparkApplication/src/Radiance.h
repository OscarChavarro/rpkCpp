#ifndef __RADIANCE__
#define __RADIANCE__

#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "options/GeneralOptions.h"

#ifdef RAYTRACING_ENABLED
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapConfig.h"
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#endif

class Radiance final {
  public:
    /**
    Creates the radiance method of --radiance-method; the stochastic
    relaxation methods set the defaults of their states here
    */
    static RadianceMethod *createRadianceMethod(
            GeneralOptions::RadianceMethodChoice method
#ifdef RAYTRACING_ENABLED
            ,
            StochasticRelaxation &stochasticRelaxationState,
            ElementHierarchyState &elementHierarchyState,
            StochasticRadiosityBasisState &stochasticRadiosityBasisState,
            PhotonMapState &photonMapState,
            PhotonMapConfig &photonMapConfig
#endif
            );
    static void setRadianceMethod(RadianceMethod *radianceMethod, Scene *scene, ToneMappingContext *toneMapOptions);
};

#endif
