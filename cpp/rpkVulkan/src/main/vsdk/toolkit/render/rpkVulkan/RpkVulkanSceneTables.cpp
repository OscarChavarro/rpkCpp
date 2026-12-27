#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanCameraRayPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFacePacker.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"

RpkVulkanSceneTables::RpkVulkanSceneTables(): tables(), faceBounds(), numberOfFaces(0), problem()
{
}

const BinnedSahHierarchy *
RpkVulkanSceneTables::collectFaces(
    const Scene &scene,
    PlanarFaceTable &faces,
    java::ArrayList<int> &faceIndices,
    java::ArrayList<double> &bounds,
    java::String &problem)
{
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    if ( preparedScene.getIndexMethod() != SceneIndexMethod::WALD2007_BINNED_SAH ) {
        problem = "the device needs the wald2007 acceleration method";
        return nullptr;
    }
    if ( preparedScene.getUnboundedPrimitives().size() > 0 ) {
        problem = "the scene has faces without bounds";
        return nullptr;
    }
    for ( int i = 0; i < preparedScene.getNumberOfPrimitives(); i++ ) {
        const int primitive = preparedScene.getPrimitiveAt(i);
        faces.addFace(scene.getFace(primitive)->getFace());
        faceIndices.add(primitive);
        const double *box = preparedScene.getBounds(primitive);
        for ( int k = 0; k < 6; k++ ) {
            bounds.add(box[k]);
        }
    }
    faces.close();
    return &static_cast<const BinnedSahSpatialIndex *>(preparedScene.getIndex())->getHierarchy();
}

bool
RpkVulkanSceneTables::addFaces(const Scene &scene) {
    PlanarFaceTable faces;
    java::ArrayList<int> faceIndices;
    const BinnedSahHierarchy *hierarchy = collectFaces(scene, faces, faceIndices, faceBounds, problem);
    if ( hierarchy == nullptr ) {
        return false;
    }
    numberOfFaces = faces.getNumberOfFaces();
    VulkanPlanarFacePacker::pack(faces, tables);
    // The first entry of a leaf is its first face in the table
    tables.addHierarchy(*hierarchy, 0);
    return true;
}

bool
RpkVulkanSceneTables::build(const Scene &scene, const double epsilon) {
    tables.clear();
    faceBounds.clear();
    numberOfFaces = 0;
    problem = "";
    VulkanCameraRayPacker::pack(*scene.camera, epsilon, tables);
    return addFaces(scene);
}

const VulkanGeometryTables &
RpkVulkanSceneTables::getTables() const {
    return tables;
}

const java::ArrayList<double> &
RpkVulkanSceneTables::getFaceBounds() const {
    return faceBounds;
}

int
RpkVulkanSceneTables::getNumberOfFaces() const {
    return numberOfFaces;
}

const java::String &
RpkVulkanSceneTables::getProblem() const {
    return problem;
}
