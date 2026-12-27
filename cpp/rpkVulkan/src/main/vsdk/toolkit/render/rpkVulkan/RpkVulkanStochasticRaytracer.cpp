#include "java/lang/System.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticRaytracingPass.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticRaytracingTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticRaytracer.h"

constexpr char RpkVulkanStochasticRaytracer::NAME[];

RpkVulkanStochasticRaytracer::RpkVulkanStochasticRaytracer(
    RpkVulkanDevice *inDevice, StochasticRayTracingState &inState):
    device(inDevice), state(inState), lastImage(nullptr), failed(false)
{
}

RpkVulkanStochasticRaytracer::~RpkVulkanStochasticRaytracer() {
    terminate();
}

void
RpkVulkanStochasticRaytracer::defaults() {
}

const char *
RpkVulkanStochasticRaytracer::getName() const {
    return NAME;
}

void
RpkVulkanStochasticRaytracer::initialize(const java::ArrayList<Patch *> * /*lightPatches*/) const {
}

void
RpkVulkanStochasticRaytracer::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod * /*radianceMethod*/,
    ToneMappingContext *toneMapOptions,
    const bool /*smoothShading*/,
    const bool /*backfaceCulling*/,
    const double epsilon) const
{
    terminate();
    // Until there is an image
    failed = true;
    const long long start = java::System::nanoTime();
    RpkVulkanSceneTables tables;
    if ( !tables.build(*scene, epsilon) ) {
        Logger::reportMessage("RpkVulkanStochasticRaytracer", Logger::ERROR, "", "--gpu: " + tables.getProblem());
        return;
    }
    RpkVulkanStochasticRaytracingTables raytracingTables;
    if ( !raytracingTables.build(*scene, state) ) {
        Logger::reportMessage("RpkVulkanStochasticRaytracer", Logger::ERROR, "",
            "--gpu: " + raytracingTables.getProblem());
        return;
    }
    if ( !device->uploadScene(tables) ) {
        return;
    }
    const long long uploaded = java::System::nanoTime();

    const CameraRaySampler raySampler(*scene->camera);
    const int width = static_cast<int>(raySampler.getViewportXSize());
    const int height = static_cast<int>(raySampler.getViewportYSize());
    RpkVulkanStochasticRaytracingPass pass(*device);
    if ( !pass.compute(width, height, raytracingTables) ) {
        return;
    }
    const long long finished = java::System::nanoTime();

    // StochasticRaytracingConfiguration: the screen stores plain radiance
    ScreenBuffer *screenBuffer = new ScreenBuffer(nullptr, &raySampler, toneMapOptions);
    screenBuffer->setFactor(1.0);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            screenBuffer->add(x, y, pass.getRadiance(x, y));
        }
    }
    lastImage = screenBuffer;
    failed = false;
    java::System::out.printf(
        "Vulkan stochastic raytracing on %s (%s precision, %s): %d faces, %s, %d samples per pixel, scene %g secs, "
        "image %g secs.\n",
        device->getSession().getDeviceName().c_str(), device->isDoublePrecision() ? "double" : "single",
        device->isHardwareRays() ? "rtx" : "gpu-compute",
        tables.getNumberOfFaces(), raytracingTables.describe().c_str(), state.samplesPerPixel,
        static_cast<double>(uploaded - start) / 1000000000.0,
        static_cast<double>(finished - uploaded) / 1000000000.0);
    pass.getTracingTime().print(getName());
    device->printMemoryUsage();
    if ( ip != nullptr ) {
        screenBuffer->writeFile(ip);
    }
}

bool
RpkVulkanStochasticRaytracer::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( lastImage == nullptr ) {
        return false;
    }
    lastImage->writeFile(imageOutputTarget);
    return true;
}

bool
RpkVulkanStochasticRaytracer::hasFailed() const {
    return failed;
}

void
RpkVulkanStochasticRaytracer::terminate() const {
    if ( lastImage != nullptr ) {
        delete lastImage;
        lastImage = nullptr;
    }
}
