#ifndef __RT_STOCHASTIC_PHOTON_MAP__
#define __RT_STOCHASTIC_PHOTON_MAP__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/raytracing/SamplerConfig.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Seed.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/SeedConfig.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ScatterInfo.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StorageReadout.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class StochRaytrConfig {
  private:
    void
    initDependentVars(
        const ArrayList<Patch *> *lightList,
        const RadianceMethod *radianceMethod,
        LightList *&rayTracingLightList);

  public:
    int samplesPerPixel;

    int nextEventSamples;
    RayTracingLightMode lightMode;

    RayTracingRadMode radMode;

    int scatterSamples;
    int firstDGSamples;
    RayTracingSamplingMode reflectionSampling;
    bool separateSpecular;

    bool backgroundIndirect; // Use background in reflections (indirect)
    bool backgroundDirect; // Use background when no surface is hit (direct)
    bool backgroundSampling; // Use light sampling
    int doFrameCoherent;
    int doCorrelatedSampling;
    long int baseSeed;

    // Independent variables
    ScreenBuffer *screen;
    ToneMappingContext *toneMapOptions;

    // Variables derived from user options
    // All variables must not change during raytracing...
    SamplerConfig samplerConfig;
    SeedConfig seedConfig;

    // Scatter info blocks

    // Scattering info for the part of light
    // transport that is used from storage
    // (Diffuse for getTopLevelPatchRad, Diffuse & Glossy for photon map methods)
    ScatterInfo siStorage;

    // Maximum 1 scattering block per component
    ScatterInfo siOthers[ScatteringComponent::SCATTERING_COMPONENTS];
    int siOthersCount;

    StorageReadout initialReadout;
    void
    init(
        const CameraRaySampler *defaultCamera,
        const StochasticRayTracingState &state,
        const ArrayList<Patch *> *lightList,
        const RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        LightList *&rayTracingLightList);

    // Constructors
    StochRaytrConfig(
            const CameraRaySampler *defaultCamera,
            StochasticRayTracingState &state,
            ArrayList<Patch *> *lightList,
            RadianceMethod *radianceMethod,
            ToneMappingContext *inToneMapOptions,
            LightList *&rayTracingLightList);

    ~StochRaytrConfig();
};

inline
StochRaytrConfig::StochRaytrConfig(
            const CameraRaySampler *defaultCamera,
            StochasticRayTracingState &state,
            ArrayList<Patch *> *lightList,
            RadianceMethod *radianceMethod,
            ToneMappingContext *inToneMapOptions,
            LightList *&rayTracingLightList) : samplesPerPixel(), nextEventSamples(), lightMode(POWER_LIGHTS), radMode(STORED_NONE), scatterSamples(), firstDGSamples(), reflectionSampling(BRDF_SAMPLING), separateSpecular(), backgroundIndirect(), backgroundDirect(), backgroundSampling(), doFrameCoherent(), doCorrelatedSampling(), baseSeed(), screen(), toneMapOptions(), samplerConfig(), seedConfig(), siStorage(), siOthers(), siOthersCount(), initialReadout(SCATTER) {
    init(defaultCamera, state, lightList, radianceMethod, inToneMapOptions, rayTracingLightList);
}

inline
StochRaytrConfig::~StochRaytrConfig() {
    samplerConfig.releaseVars();
}

#endif

#endif
