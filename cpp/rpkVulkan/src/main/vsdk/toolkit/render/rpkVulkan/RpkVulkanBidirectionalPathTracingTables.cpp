#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanBidirectionalPathTracingTables.h"

RpkVulkanBidirectionalPathTracingTables::RpkVulkanBidirectionalPathTracingTables():
    tables(), splatsPerSample(0), problem()
{
}

/** Whether the device runs the bidirectional path tracer of `config` on `scene` */
bool
RpkVulkanBidirectionalPathTracingTables::isSupported(
    const Scene &scene, const BidirectionalPathRaytracerConfig &config)
{
    if ( config.useSpars || config.doDensityEstimation ) {
        problem = "bidirectional path tracing on the device has no SPaRs or density estimation";
        return false;
    }
    if ( config.eliminateSpikes ) {
        problem = "bidirectional path tracing on the device does not eliminate spikes";
        return false;
    }
    if ( config.maximumEyePathDepth > PATH_DEPTH_CAPACITY || config.maximumLightPathDepth > PATH_DEPTH_CAPACITY ) {
        problem = java::String::format(
            "bidirectional path tracing on the device traces sub-paths of %d nodes at most", PATH_DEPTH_CAPACITY);
        return false;
    }
    if ( !tables.isSupportedScene(scene, "bidirectional path tracing") ) {
        problem = tables.getProblem();
        return false;
    }
    return true;
}

/**
What LightList::computeOneLightImportanceReal reads of a light: its weight,
middle point and normal, then its vertices with their normals (the normal of
the light without one), in the order of BPT_LIGHT_* of
bidirectionalPathTracingTables.glsl
*/
void
RpkVulkanBidirectionalPathTracingTables::addLight(const Patch &light) {
    tables.addNumber(RpkVulkanPathTables::lightFlux(light));
    tables.addNumber(light.midPoint());
    tables.addNumber(light.getNormal());
    tables.addNumber(static_cast<double>(light.getNumberOfVertices()));
    /// BORROW: result of `getVertices`; valid in this function; never deleted here.
    RpkVertex *const *verticesRef = light.getVertices();
    for ( int k = 0; k < LIGHT_VERTICES; k++ ) {
        tables.addNumber(k < light.getNumberOfVertices() ? *verticesRef[k]->point : Vector3Dd(0.0, 0.0, 0.0));
    }
    for ( int k = 0; k < LIGHT_VERTICES; k++ ) {
        if ( k < light.getNumberOfVertices() && verticesRef[k]->normal != nullptr ) {
            tables.addNumber(*verticesRef[k]->normal);
        } else {
            tables.addNumber(light.getNormal());
        }
    }
}

bool
RpkVulkanBidirectionalPathTracingTables::build(const Scene &scene, const BidirectionalPathTracingState &state) {
    splatsPerSample = 0;
    const BidirectionalPathRaytracerConfig &config = state.baseConfig;
    if ( state.saveSubsequentImages ) {
        problem = "bidirectional path tracing on the device does not save subsequent images";
        return false;
    }
    if ( !isSupported(scene, config) ) {
        return false;
    }
    // UniformLightSampler of the light sub-paths: lights chosen by their flux
    tables.build(scene, HEADER_INTEGERS, true);

    // BidirectionalPathRaytracer::execute: the sampler configurations
    const int eyeDepth = config.maximumEyePathDepth < 1 ? 1 : config.maximumEyePathDepth;
    const int lightDepth = config.maximumLightPathDepth;
    int divisions1;
    int divisions2;
    tables.setHeaderInteger(0, config.samplesPerPixel);
    StratifiedSampling2D::getNumberOfDivisions(config.samplesPerPixel, &divisions1, &divisions2);
    tables.setHeaderInteger(1, divisions1);
    tables.setHeaderInteger(2, divisions2);
    tables.setHeaderInteger(7, config.minimumPathDepth);
    tables.setHeaderInteger(8, config.maximumPathDepth);
    tables.setHeaderInteger(9, static_cast<int32_t>(BASE_SEED));
    tables.setHeaderInteger(MAXIMUM_EYE_DEPTH, eyeDepth);
    tables.setHeaderInteger(MAXIMUM_LIGHT_DEPTH, lightDepth);
    tables.setHeaderInteger(IMPORTANT_LIGHTS, config.sampleImportantLights ? 1 : 0);
    // Paths with one eye node: one for each light node, up to the longest path
    splatsPerSample = lightDepth < config.maximumPathDepth - 1 ? lightDepth : config.maximumPathDepth - 1;
    if ( splatsPerSample < 0 ) {
        splatsPerSample = 0;
    }
    tables.setHeaderInteger(SPLATS_PER_SAMPLE, splatsPerSample);

    // BPT_* numbers: the samples of the image, the flux of the lights and the
    // camera of RayTools::eyeNodeVisible, then the lights
    tables.setHeaderInteger(BPT_NUMBERS, tables.getNumberCount());
    const CameraRaySampler raySampler(*scene.camera);
    const double totalSamples = static_cast<double>(
        config.samplesPerPixel * static_cast<int>(raySampler.getViewportXSize()) *
        static_cast<int>(raySampler.getViewportYSize()));
    tables.addNumber(totalSamples);
    tables.addNumber(tables.getTotalFlux());
    tables.addNumber(raySampler.getViewPlaneWidth());
    tables.addNumber(raySampler.getViewPlaneHeight());
    tables.addNumber(raySampler.getLeft());
    tables.addNumber(raySampler.getUp());
    for ( int i = 0; i < tables.getNumberOfLights(); i++ ) {
        addLight(*tables.getLight(i));
    }
    return true;
}

int
RpkVulkanBidirectionalPathTracingTables::getSplatsPerSample() const {
    return splatsPerSample;
}

const java::ArrayList<double> &
RpkVulkanBidirectionalPathTracingTables::getNumbers() const {
    return tables.getNumbers();
}

const java::ArrayList<int32_t> &
RpkVulkanBidirectionalPathTracingTables::getIntegers() const {
    return tables.getIntegers();
}

const java::String &
RpkVulkanBidirectionalPathTracingTables::getProblem() const {
    return problem;
}

java::String
RpkVulkanBidirectionalPathTracingTables::describe() const {
    return tables.describe();
}
