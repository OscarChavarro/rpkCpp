#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayMattingPass.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayMatter.h"

constexpr char RpkVulkanRayMatter::NAME[];
const unsigned short RpkVulkanRayMatter::SEED[3] = {0x1234, 0x5678, 0x9ABC};

RpkVulkanRayMatter::RpkVulkanRayMatter(
    RpkVulkanDevice *inDevice,
    RayMatterState &inRayMatterState,
    ToneMappingContext *inToneMapOptions):
    device(inDevice), rayMatterState(inRayMatterState), toneMapOptions(inToneMapOptions),
    lastImage(nullptr), failed(false)
{
}

RpkVulkanRayMatter::~RpkVulkanRayMatter() {
    terminate();
}

void
RpkVulkanRayMatter::defaults() {
}

const char *
RpkVulkanRayMatter::getName() const {
    return NAME;
}

void
RpkVulkanRayMatter::initialize(const java::ArrayList<Patch *> * /*lightPatches*/) const {
}

void
RpkVulkanRayMatter::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod * /*radianceMethod*/,
    ToneMappingContext * /*toneMapOptions*/,
    bool /*smoothShading*/,
    bool /*backfaceCulling*/,
    const double epsilon) const
{
    terminate();
    // Until there is an image
    failed = true;
    const long long start = java::System::nanoTime();
    RpkVulkanSceneTables tables;
    if ( !tables.build(*scene, epsilon) ) {
        Logger::reportMessage("RpkVulkanRayMatter", Logger::ERROR, "", "--gpu: " + tables.getProblem());
        return;
    }
    if ( !device->uploadScene(tables) ) {
        return;
    }
    const long long uploaded = java::System::nanoTime();

    const CameraRaySampler raySampler(*scene->camera);
    const int width = static_cast<int>(raySampler.getViewportXSize());
    const int height = static_cast<int>(raySampler.getViewportYSize());
    RpkVulkanRayMattingPass pass(*device);
    if ( !pass.compute(width, height, rayMatterState.samplesPerPixel, static_cast<int>(rayMatterState.filter), SEED) ) {
        return;
    }
    const long long computed = java::System::nanoTime();

    ScreenBuffer *screenBuffer = new ScreenBuffer(nullptr, &raySampler, toneMapOptions);
    screenBuffer->setRgbImage(true);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            // As RayMatter::doMatting
            double value = (pass.getHits(x, y) / static_cast<double>(rayMatterState.samplesPerPixel));
            if ( value > 1.0 ) {
                value = 1.0;
            }
            screenBuffer->add(x, y, ColorRgb(value, value, value));
        }
    }
    lastImage = screenBuffer;
    failed = false;
    java::System::out.printf(
        "Vulkan ray matting on %s (%s precision, %s): %d faces, scene %g secs, image %g secs.\n",
        device->getSession().getDeviceName().c_str(), device->isDoublePrecision() ? "double" : "single",
        device->isHardwareRays() ? "rtx" : "gpu-compute",
        tables.getNumberOfFaces(), static_cast<double>(uploaded - start) / 1000000000.0,
        static_cast<double>(computed - uploaded) / 1000000000.0);
    pass.getTracingTime().print(getName());
    device->printMemoryUsage();
    if ( ip != nullptr ) {
        screenBuffer->writeFile(ip);
    }
}

bool
RpkVulkanRayMatter::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( lastImage == nullptr ) {
        return false;
    }
    lastImage->writeFile(imageOutputTarget);
    return true;
}

bool
RpkVulkanRayMatter::hasFailed() const {
    return failed;
}

void
RpkVulkanRayMatter::terminate() const {
    if ( lastImage != nullptr ) {
        delete lastImage;
        lastImage = nullptr;
    }
}
