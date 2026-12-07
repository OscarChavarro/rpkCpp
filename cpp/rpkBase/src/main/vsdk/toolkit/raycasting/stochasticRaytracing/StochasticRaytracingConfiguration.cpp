#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/material/BsdfComponentInfo.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/raycasting/raytracing/EyeSampler.h"
#include "vsdk/toolkit/raycasting/raytracing/SpecularSampler.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightSampler.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapSampler.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingConfiguration.h"

#ifdef RAYTRACING_ENABLED

Seed SeedConfig::xOrSeed;

void
StochasticRaytracingConfiguration::init(
    const CameraRaySampler *defaultCamera,
    const StochasticRayTracingState &state,
    const java::ArrayList<Patch *> *lightList,
    const RadianceMethod *radianceMethod,
    ToneMappingContext *inToneMapOptions,
    LightList *&rayTracingLightList,
    bool createScreen)
{
    // Copy state options

    samplesPerPixel = state.samplesPerPixel;

    radMode = state.radMode;

    backgroundIndirect = state.backgroundIndirect;
    backgroundDirect = state.backgroundDirect;
    backgroundSampling = state.backgroundSampling;
    doFrameCoherent = state.doFrameCoherent;
    doCorrelatedSampling = state.doCorrelatedSampling;
    baseSeed = state.baseSeed;

    if ( radMode != RayTracingRadMode::STORED_NONE ) {
        if ( radianceMethod == nullptr ) {
            Logger::reportMessage("StochasticRaytracingConfiguration", Logger::ERROR, "Stored Radiance", "No radiance method active, using no storage");
        } else if ( (radMode == RayTracingRadMode::STORED_PHOTON_MAP) && (radianceMethod->className != PHOTON_MAP) ) {
            Logger::reportMessage("StochasticRaytracingConfiguration", Logger::ERROR, "Stored Radiance", "Photon map method not active, using no storage");
        }
        radMode = RayTracingRadMode::STORED_NONE;
    }

    if ( state.nextEvent ) {
        nextEventSamples = state.nextEventSamples;
    } else {
        nextEventSamples = 0;
    }
    lightMode = state.lightMode;

    reflectionSampling = state.reflectionSampling;

    if ( reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING
      && radMode == RayTracingRadMode::STORED_INDIRECT ) {
        Logger::reportMessage("StochasticRaytracingConfiguration", Logger::ERROR, "Classical raytracing", "Incompatible with extended final gather, using storage directly");
        radMode = RayTracingRadMode::STORED_DIRECT;
    }

    scatterSamples = state.scatterSamples;
    if ( state.differentFirstDG ) {
        firstDGSamples = state.firstDGSamples;
    } else {
        firstDGSamples = scatterSamples;
    }

    separateSpecular = state.separateSpecular;

    if ( reflectionSampling == RayTracingSamplingMode::PHOTON_MAP_SAMPLING ) {
        Logger::reportMessage("StochasticRaytracingConfiguration", Logger::WARNING, "Fresnel Specular Sampling", "always uses separate specular");
        separateSpecular = true;  // Always separate specular with photon map
    }

    samplerConfig.minDepth = state.minPathDepth;
    samplerConfig.maxDepth = state.maxPathDepth;

    toneMapOptions = inToneMapOptions;
    if ( toneMapOptions == nullptr ) {
        Logger::reportMessage("StochasticRaytracingConfiguration", Logger::FATAL_ERROR, "StochasticRaytracingConfiguration::init", "Tone mapping context not set");
    }

    if ( createScreen ) {
        screen = new ScreenBuffer(nullptr, defaultCamera, toneMapOptions);
        screen->setFactor(1.0); // We're storing plain radiance
    }

    initDependentVars(lightList, radianceMethod, rayTracingLightList);
}

void
StochasticRaytracingConfiguration::initDependentVars(
    const java::ArrayList<Patch *> *lightList,
    const RadianceMethod *radianceMethod,
    LightList *&rayTracingLightList)
{
    // Sampler configuration
    samplerConfig.pointSampler = new EyeSampler;
    samplerConfig.dirSampler = new PixelSampler;

    switch ( reflectionSampling ) {
        case RayTracingSamplingMode::BRDF_SAMPLING:
            samplerConfig.surfaceSampler = new BsdfSampler;
            break;
        case RayTracingSamplingMode::PHOTON_MAP_SAMPLING:
            samplerConfig.surfaceSampler = new PhotonMapSampler;
            break;
        case RayTracingSamplingMode::CLASSICAL_SAMPLING:
            samplerConfig.surfaceSampler = new SpecularSampler;
            break;
        default:
            Logger::reportMessage("StochasticRaytracingConfiguration", Logger::ERROR, "SR CONFIG::initDependentVars", "Wrong sampling mode");
    }

    // Scatter info blocks
    // Storage block
    int storeFlags;

    if ((radianceMethod == nullptr) || (radMode == RayTracingRadMode::STORED_NONE) ) {
        storeFlags = ScatteringComponent::NONE;
    } else {
        if ( radianceMethod->className == PHOTON_MAP ) {
            storeFlags = BsdfComponentInfo::BSDF_GLOSSY_COMPONENT | BsdfComponentInfo::BSDF_DIFFUSE_COMPONENT;
        } else {
            storeFlags = ScatteringComponent::REFLECTION_DIFFUSE;
        }
    }

    initialReadout = StorageReadout::SCATTER;

    switch ( radMode ) {
        case RayTracingRadMode::STORED_NONE:
            siStorage.flags = ScatteringComponent::NONE;
            siStorage.nrSamplesBefore = 0;
            siStorage.nrSamplesAfter = 0;
            break;
        case RayTracingRadMode::STORED_DIRECT:
            siStorage.flags = storeFlags;
            siStorage.nrSamplesBefore = 0;
            siStorage.nrSamplesAfter = 0;
            initialReadout = StorageReadout::READ_NOW;
            break;
        case RayTracingRadMode::STORED_INDIRECT:
        case RayTracingRadMode::STORED_PHOTON_MAP:
            siStorage.flags = storeFlags;
            siStorage.nrSamplesBefore = firstDGSamples;
            siStorage.nrSamplesAfter = 0;
            break;
        default:
            Logger::reportMessage("StochasticRaytracingConfiguration", Logger::ERROR, "SR CONFIG::initDependentVars", "Wrong Rad Mode");
    }

    // Other blocks, this is non storage with optional
    // separation of specular components

    int remainingFlags = BsdfComponentInfo::BSDF_ALL_COMPONENTS & ~storeFlags;
    int siIndex = 0;

    if ( separateSpecular ) {
        int flags;

        // spec reflection

        if ( reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING ) {
            flags = remainingFlags & (ScatteringComponent::REFLECTION_SPECULAR |
                                      ScatteringComponent::REFLECTION_GLOSSY); // Glossy == Specular in classic
        } else {
            flags = remainingFlags & ScatteringComponent::REFLECTION_SPECULAR;
        }

        if ( flags ) {
            siOthers[siIndex].flags = flags;
            siOthers[siIndex].nrSamplesBefore = scatterSamples;
            siOthers[siIndex].nrSamplesAfter = scatterSamples;
            siIndex++;
            remainingFlags &= ~flags;
        }

        // Spec transmission
        if ( reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING ) {
            flags = remainingFlags & (ScatteringComponent::TRANSMISSION_SPECULAR |
                                      ScatteringComponent::TRANSMISSION_GLOSSY); // Glossy == Specular in classic
        } else {
            flags = remainingFlags & ScatteringComponent::TRANSMISSION_SPECULAR;
        }

        if ( flags ) {
            siOthers[siIndex].flags = flags;
            siOthers[siIndex].nrSamplesBefore = scatterSamples;
            siOthers[siIndex].nrSamplesAfter = scatterSamples;
            siIndex++;
            remainingFlags &= ~flags;
        }
    }

    // Glossy or diffuse with different firstDGSamples

    if ( reflectionSampling != RayTracingSamplingMode::CLASSICAL_SAMPLING
       && scatterSamples != firstDGSamples ) {
        int gdFlags = remainingFlags &
                      (BsdfComponentInfo::BSDF_DIFFUSE_COMPONENT | BsdfComponentInfo::BSDF_GLOSSY_COMPONENT);
        if ( gdFlags ) {
            siOthers[siIndex].flags = gdFlags;
            siOthers[siIndex].nrSamplesBefore = firstDGSamples;
            siOthers[siIndex].nrSamplesAfter = scatterSamples;
            siIndex++;
            remainingFlags &= ~gdFlags;
        }
    }

    if ( reflectionSampling == RayTracingSamplingMode::CLASSICAL_SAMPLING ) {
        // Classical: Diffuse, with no scattering
        int dFlags = remainingFlags & BsdfComponentInfo::BSDF_DIFFUSE_COMPONENT;

        if ( dFlags ) {
            siOthers[siIndex].flags = dFlags;
            siOthers[siIndex].nrSamplesBefore = 0;
            siOthers[siIndex].nrSamplesAfter = 0;
            siIndex++;
            remainingFlags &= ~dFlags;
        }
    }

    // All other flags (possibly none) just get scattered normally
    if ( remainingFlags ) {
        siOthers[siIndex].flags = remainingFlags;
        siOthers[siIndex].nrSamplesBefore = scatterSamples;
        siOthers[siIndex].nrSamplesAfter = scatterSamples;
        siIndex++;
    }

    siOthersCount = siIndex;

    // Main init the light list
    if ( rayTracingLightList != nullptr ) {
        delete rayTracingLightList;
    }

    rayTracingLightList = new LightList(lightList, backgroundSampling);

    if ( lightMode == RayTracingLightMode::IMPORTANT_LIGHTS ) {
        samplerConfig.neSampler = new ImportantLightSampler(rayTracingLightList);
    } else {
        samplerConfig.neSampler = new UniformLightSampler(rayTracingLightList);
    }

    // Main init the seed config
    seedConfig.init(samplerConfig.maxDepth);
}

#endif
