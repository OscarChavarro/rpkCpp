#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkRadianceMethod.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticJacobiRadianceMethod.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanGalerkinTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayCastingPass.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDiscontinuityTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanPhotonTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRayCaster.h"

constexpr char RpkVulkanRayCaster::NAME[];

RpkVulkanRayCaster::RpkVulkanRayCaster(RpkVulkanDevice *inDevice): device(inDevice), lastImage(nullptr), failed(false)
{
}

RpkVulkanRayCaster::~RpkVulkanRayCaster() {
    terminate();
}

void
RpkVulkanRayCaster::defaults() {
}

const char *
RpkVulkanRayCaster::getName() const {
    return NAME;
}

void
RpkVulkanRayCaster::initialize(const java::ArrayList<Patch *> * /*lightPatches*/) const {
}

/**
The tables of the solution of a radiance method that the device evaluates,
or null
/// OWN (return): new object; the caller deletes it
*/
RpkVulkanRadianceTables *
RpkVulkanRayCaster::createRadianceTables(
    const Scene &scene,
    const RadianceMethod *radianceMethod,
    const bool smoothShading,
    const double epsilon) const
{
    /// BORROW: `radianceMethod`; valid in this function; never deleted here.
    const GalerkinRadianceMethod *galerkinRef = dynamic_cast<const GalerkinRadianceMethod *>(radianceMethod);
    if ( galerkinRef != nullptr ) {
        RpkVulkanGalerkinTables *tables = new RpkVulkanGalerkinTables();
        tables->build(scene, galerkinRef->getSolver(),
            galerkinRef->getSolver().isSolutionOnDevice() ? device->getLightTransport() : nullptr);
        return tables;
    }
    if ( dynamic_cast<const StochasticJacobiRadianceMethod *>(radianceMethod) != nullptr ||
         dynamic_cast<const RandomWalkRadianceMethod *>(radianceMethod) != nullptr ) {
        RpkVulkanStochasticTables *tables = new RpkVulkanStochasticTables();
        tables->build(scene, epsilon);
        return tables;
    }
    /// BORROW: `radianceMethod`; valid in this function; never deleted here.
    const DiscontinuityMeshingRadianceMethod *meshingRef =
        dynamic_cast<const DiscontinuityMeshingRadianceMethod *>(radianceMethod);
    if ( meshingRef != nullptr ) {
        RpkVulkanDiscontinuityTables *tables = new RpkVulkanDiscontinuityTables();
        tables->build(scene, *meshingRef, smoothShading);
        return tables;
    }
    /// BORROW: `radianceMethod`; valid in this function; never deleted here.
    const PhotonMapRadianceMethod *photonMapRef = dynamic_cast<const PhotonMapRadianceMethod *>(radianceMethod);
    if ( photonMapRef != nullptr ) {
        RpkVulkanPhotonTables *tables = new RpkVulkanPhotonTables();
        if ( !tables->build(scene, *photonMapRef, epsilon) ) {
            Logger::reportMessage("RpkVulkanRayCaster", Logger::ERROR, "", "--gpu: " + tables->getProblem());
            delete tables;
            return nullptr;
        }
        return tables;
    }
    return nullptr;
}

bool
RpkVulkanRayCaster::isSupported(const RadianceMethod *radianceMethod) {
    return dynamic_cast<const GalerkinRadianceMethod *>(radianceMethod) != nullptr ||
        dynamic_cast<const StochasticJacobiRadianceMethod *>(radianceMethod) != nullptr ||
        dynamic_cast<const RandomWalkRadianceMethod *>(radianceMethod) != nullptr ||
        dynamic_cast<const DiscontinuityMeshingRadianceMethod *>(radianceMethod) != nullptr ||
        dynamic_cast<const PhotonMapRadianceMethod *>(radianceMethod) != nullptr;
}

void
RpkVulkanRayCaster::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod *radianceMethod,
    ToneMappingContext *toneMapOptions,
    const bool smoothShading,
    const bool backfaceCulling,
    const double epsilon) const
{
    terminate();
    // Until there is an image
    failed = true;
    if ( !isSupported(radianceMethod) ) {
        Logger::reportMessage("RpkVulkanRayCaster", Logger::ERROR, "",
            "--gpu: ray casting on the device does not have this radiance method");
        return;
    }
    const long long start = java::System::nanoTime();
    RpkVulkanSceneTables tables;
    if ( !tables.build(*scene, epsilon) ) {
        Logger::reportMessage("RpkVulkanRayCaster", Logger::ERROR, "", "--gpu: " + tables.getProblem());
        return;
    }
    RpkVulkanRadianceTables *radianceTables = createRadianceTables(*scene, radianceMethod, smoothShading, epsilon);
    if ( radianceTables == nullptr ) {
        return;
    }
    if ( !device->uploadScene(tables) ) {
        delete radianceTables;
        return;
    }
    const long long uploaded = java::System::nanoTime();

    const CameraRaySampler raySampler(*scene->camera);
    const int width = static_cast<int>(raySampler.getViewportXSize());
    const int height = static_cast<int>(raySampler.getViewportYSize());
    RpkVulkanRayCastingPass pass(*device);
    const bool computed = pass.compute(
        width, height, *radianceTables, backfaceCulling, smoothShading, scene->camera->getNearPlaneDistance());
    const java::String description = radianceTables->describe();
    delete radianceTables;
    if ( !computed ) {
        return;
    }
    const long long finished = java::System::nanoTime();

    ScreenBuffer *screenBuffer = new ScreenBuffer(nullptr, &raySampler, toneMapOptions);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            screenBuffer->add(x, y, pass.getRadiance(x, y));
        }
    }
    lastImage = screenBuffer;
    failed = false;
    java::System::out.printf(
        "Vulkan ray casting on %s (%s precision, %s): %d faces, %s, scene %g secs, image %g secs.\n",
        device->getSession().getDeviceName().c_str(), device->isDoublePrecision() ? "double" : "single",
        device->isHardwareRays() ? "rtx" : "gpu-compute",
        tables.getNumberOfFaces(), description.c_str(), static_cast<double>(uploaded - start) / 1000000000.0,
        static_cast<double>(finished - uploaded) / 1000000000.0);
    pass.getTracingTime().print(getName());
    device->printMemoryUsage();
    if ( ip != nullptr ) {
        screenBuffer->writeFile(ip);
    }
}

bool
RpkVulkanRayCaster::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( lastImage == nullptr ) {
        return false;
    }
    lastImage->writeFile(imageOutputTarget);
    return true;
}

bool
RpkVulkanRayCaster::hasFailed() const {
    return failed;
}

bool
RpkVulkanRayCaster::usesDeviceSolution() const {
    return true;
}

void
RpkVulkanRayCaster::terminate() const {
    if ( lastImage != nullptr ) {
        delete lastImage;
        lastImage = nullptr;
    }
}
