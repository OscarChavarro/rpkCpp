#ifndef __RPK_VULKAN_LINK_EVALUATOR__
#define __RPK_VULKAN_LINK_EVALUATOR__

#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDevice.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLightTransport.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLinkEvaluator.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
A Galerkin solve on the GPU: its links (shadow rays, form factors, errors and
the decision to refine) and its light transport, by VITRAL's
VulkanLinkEvaluator and VulkanLightTransport over the faces of the
scene, known by their index in its face table as in GalerkinSceneVisibility,
with the hierarchy of SceneQuery.
*/
class RpkVulkanLinkEvaluator final {
  private:
    RpkVulkanDevice &device;
    VulkanLinkEvaluator evaluator;
    VulkanLightTransport transport; // After the evaluator that it uses

  public:
    /// BORROW: `inDevice`: open; outlives this object
    explicit RpkVulkanLinkEvaluator(RpkVulkanDevice &inDevice);
    ~RpkVulkanLinkEvaluator();
    RpkVulkanLinkEvaluator(const RpkVulkanLinkEvaluator &) = delete;
    RpkVulkanLinkEvaluator &operator=(const RpkVulkanLinkEvaluator &) = delete;

    /** @return false, with a message, when the device cannot hold the scene */
    bool create(const Scene &scene);
    /// BORROW (return): attribute `evaluator`; never deleted by the caller
    QueuedLinkEvaluator *getEvaluator();
    /// BORROW (return): attribute `transport`; never deleted by the caller
    QueuedLightTransport *getTransport();
    /** Writes the pairs of elements and the time of the device to the standard output */
    void printStatistics() const;
};

#endif
