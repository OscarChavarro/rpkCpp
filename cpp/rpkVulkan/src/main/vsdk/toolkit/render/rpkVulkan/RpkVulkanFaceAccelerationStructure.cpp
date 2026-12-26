#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasInput.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTlasInstance.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTopLevelAccelerationStructureBuilder.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanFaceAccelerationStructure.h"

const double RpkVulkanFaceAccelerationStructure::BOX_MARGIN = 1.0e-5;

RpkVulkanFaceAccelerationStructure::RpkVulkanFaceAccelerationStructure(): builder(), boxBuffer(), built(false)
{
}

RpkVulkanFaceAccelerationStructure::~RpkVulkanFaceAccelerationStructure() {
    // The owner calls destroy while its session is open
}

void
RpkVulkanFaceAccelerationStructure::build(VulkanSession &session, const java::ArrayList<double> &faceBounds) {
    destroy(session);
    const long int numberOfFaces = faceBounds.size() / 6;
    // The size of the scene, for the margin of the boxes
    double scene[6] = {0, 0, 0, 0, 0, 0};
    for ( long int i = 0; i < numberOfFaces; i++ ) {
        for ( int k = 0; k < 6; k++ ) {
            const double value = faceBounds.get(6 * i + k);
            if ( i == 0 || (k < 3 ? value < scene[k] : value > scene[k]) ) {
                scene[k] = value;
            }
        }
    }
    double extent = 1.0;
    for ( int k = 0; k < 3; k++ ) {
        extent = java::Math::max(extent, java::Math::abs(scene[k]));
        extent = java::Math::max(extent, java::Math::abs(scene[k + 3]));
        extent = java::Math::max(extent, scene[k + 3] - scene[k]);
    }
    const double margin = BOX_MARGIN * extent;
    java::ArrayList<VkAabbPositionsKHR> boxes;
    for ( long int i = 0; i < numberOfFaces; i++ ) {
        float box[6];
        for ( int k = 0; k < 6; k++ ) {
            const double value = faceBounds.get(6 * i + k);
            box[k] = static_cast<float>(k < 3 ? value - margin : value + margin);
        }
        boxes.add(VkAabbPositionsKHR{box[0], box[1], box[2], box[3], box[4], box[5]});
    }
    if ( boxes.size() == 0 ) {
        // An inactive box: the shaders always have a structure
        boxes.add(VkAabbPositionsKHR{1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f});
    }

    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    boxBuffer = session.getAllocator()->createBuffer(cmd, boxes,
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR);
    session.submitAndWait(cmd);

    java::ArrayList<VulkanBlasInput> inputs;
    inputs.add(VulkanBlasInput::fromAabbs(boxBuffer.address, static_cast<uint32_t>(boxes.size()),
        sizeof(VkAabbPositionsKHR), VK_GEOMETRY_OPAQUE_BIT_KHR | VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR));
    builder.setup(session.getDevice(), session.getAllocator(), session.getQueueFamilyIndex());
    builder.buildBlas(inputs);
    VulkanTlasInstance instance;
    instance.transform = Matrix4x4f::identityMatrix();
    java::ArrayList<VkAccelerationStructureInstanceKHR> records;
    records.add(VulkanTopLevelAccelerationStructureBuilder::toAccelerationStructureInstance(
        instance, builder.getBlasDeviceAddress(0)));
    builder.buildTlas(records);
    built = true;
}

void
RpkVulkanFaceAccelerationStructure::destroy(VulkanSession &session) {
    if ( !built ) {
        return;
    }
    builder.destroy();
    builder = VulkanRaytracingBuilderKhr();
    session.getAllocator()->destroy(boxBuffer);
    boxBuffer = VulkanBufferResource();
    built = false;
}

VkAccelerationStructureKHR
RpkVulkanFaceAccelerationStructure::getHandle() const {
    return built ? builder.getAccelerationStructure() : VK_NULL_HANDLE;
}
