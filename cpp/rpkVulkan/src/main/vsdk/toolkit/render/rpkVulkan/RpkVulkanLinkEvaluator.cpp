#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanLinkEvaluator.h"

RpkVulkanLinkEvaluator::RpkVulkanLinkEvaluator(RpkVulkanDevice &inDevice):
    device(inDevice), evaluator(&inDevice.getComputeDevice()), transport(&inDevice.getComputeDevice(), &evaluator)
{
}

RpkVulkanLinkEvaluator::~RpkVulkanLinkEvaluator() {
    device.setLightTransport(nullptr);
}

bool
RpkVulkanLinkEvaluator::create(const Scene &scene) {
    PlanarFaceTable faces;
    java::ArrayList<int> faceIndices;
    java::ArrayList<double> bounds;
    java::String problem;
    const BinnedSahHierarchy *hierarchy = RpkVulkanSceneTables::collectFaces(scene, faces, faceIndices, bounds, problem);
    if ( hierarchy != nullptr && evaluator.create(faces, faceIndices, *hierarchy, bounds) ) {
        if ( !transport.create() ) {
            Logger::reportMessage("RpkVulkanLinkEvaluator", Logger::ERROR, "", "--gpu: " + transport.getProblem());
            return false;
        }
        device.setLightTransport(&transport);
        return device.checkDowngrade();
    }
    Logger::reportMessage("RpkVulkanLinkEvaluator", Logger::ERROR, "",
        "--gpu: " + (hierarchy == nullptr ? problem : evaluator.getProblem()));
    return false;
}

QueuedLinkEvaluator *
RpkVulkanLinkEvaluator::getEvaluator() {
    return &evaluator;
}

QueuedLightTransport *
RpkVulkanLinkEvaluator::getTransport() {
    return &transport;
}

void
RpkVulkanLinkEvaluator::printStatistics() const {
    java::System::out.printf(
        "Vulkan links on %s (%s precision, %s): %lld pairs of elements, device %g secs, waited for it %g secs.\n",
        device.getSession().getDeviceName().c_str(), device.isDoublePrecision() ? "double" : "single",
        device.isHardwareRays() ? "rtx" : "gpu-compute", evaluator.getNumberOfPairs(), evaluator.getDeviceSeconds(),
        evaluator.getWaitingSeconds());
    java::System::out.printf(
        "Vulkan light transport: %d elements, device %g secs in the oracle, %g secs in the transport, "
        "%g secs in copies, waited for it %g secs.\n",
        transport.getNumberOfElements(), transport.getOracleSeconds(), transport.getTransportSeconds(),
        transport.getCopySeconds(), transport.getWaitingSeconds());
    device.printMemoryUsage();
}
