#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticRaytracingTables.h"

RpkVulkanStochasticRaytracingTables::RpkVulkanStochasticRaytracingTables():
    tables(), problem()
{
}

/** Whether the device runs the stochastic raytracer of `state` on `scene` */
bool
RpkVulkanStochasticRaytracingTables::isSupported(const Scene &scene, const StochasticRayTracingState &state) {
    if ( state.reflectionSampling != RayTracingSamplingMode::BRDF_SAMPLING || state.separateSpecular ) {
        problem = "stochastic raytracing on the device has BSDF sampling of all the components only";
        return false;
    }
    if ( state.scatterSamples != 1 || (state.differentFirstDG && state.firstDGSamples != state.scatterSamples) ) {
        problem = "stochastic raytracing on the device takes one scattering sample";
        return false;
    }
    if ( state.nextEvent && state.lightMode != RayTracingLightMode::ALL_LIGHTS ) {
        problem = "stochastic raytracing on the device samples all the lights";
        return false;
    }
    if ( state.doFrameCoherent || state.doCorrelatedSampling ) {
        problem = "stochastic raytracing on the device has no frame coherent or correlated sampling";
        return false;
    }
    if ( state.maxPathDepth > PATH_DEPTH_CAPACITY ) {
        problem = java::String::format(
            "stochastic raytracing on the device traces paths of %d nodes at most", PATH_DEPTH_CAPACITY);
        return false;
    }
    if ( !tables.isSupportedScene(scene, "stochastic raytracing") ) {
        problem = tables.getProblem();
        return false;
    }
    return true;
}

bool
RpkVulkanStochasticRaytracingTables::build(const Scene &scene, const StochasticRayTracingState &state) {
    if ( !isSupported(scene, state) ) {
        return false;
    }
    // The units of all the lights are active (ALL_LIGHTS)
    tables.build(scene, HEADER_INTEGERS, false);

    // Header: the sampling of StochasticRaytracingConfiguration
    int divisions1;
    int divisions2;
    tables.setHeaderInteger(0, state.samplesPerPixel);
    StratifiedSampling2D::getNumberOfDivisions(state.samplesPerPixel, &divisions1, &divisions2);
    tables.setHeaderInteger(1, divisions1);
    tables.setHeaderInteger(2, divisions2);
    const int lightSamples = state.nextEvent ? state.nextEventSamples : 0;
    tables.setHeaderInteger(3, lightSamples);
    StratifiedSampling2D::getNumberOfDivisions(lightSamples, &divisions1, &divisions2);
    tables.setHeaderInteger(4, divisions1);
    tables.setHeaderInteger(5, divisions2);
    tables.setHeaderInteger(6, state.scatterSamples);
    tables.setHeaderInteger(7, state.minPathDepth);
    tables.setHeaderInteger(8, state.maxPathDepth);
    tables.setHeaderInteger(9, static_cast<int32_t>(static_cast<unsigned>(state.baseSeed)));
    return true;
}

const java::ArrayList<double> &
RpkVulkanStochasticRaytracingTables::getNumbers() const {
    return tables.getNumbers();
}

const java::ArrayList<int32_t> &
RpkVulkanStochasticRaytracingTables::getIntegers() const {
    return tables.getIntegers();
}

const java::String &
RpkVulkanStochasticRaytracingTables::getProblem() const {
    return problem;
}

java::String
RpkVulkanStochasticRaytracingTables::describe() const {
    return tables.describe();
}
