#ifndef __RPK_VULKAN_SCENE_TABLES__
#define __RPK_VULKAN_SCENE_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
The scene of RenderPark as the tables of VITRAL's geometryTables.glsl, laid
out as etc/vulkanShaders/renderPark/sceneTables.glsl says: the camera, the
planar faces in the order of the leaves of the hierarchy of SceneQuery (as a
PlanarFaceTable of VITRAL) and that hierarchy.
*/
class RpkVulkanSceneTables final {
  private:
    VulkanGeometryTables tables;
    java::ArrayList<double> faceBounds;
    int numberOfFaces;
    java::String problem;

    bool addFaces(const Scene &scene);

  public:
    RpkVulkanSceneTables();

    /**
    @return false, with `getProblem`, when the device cannot hold the scene
    */
    bool build(const Scene &scene, double epsilon);
    /**
    The faces of the scene in the order of the leaves of the hierarchy of
    SceneQuery
    @param faces closed on return
    @param faceIndices the index of each one in the face table of the scene
    @param bounds as getFaceBounds
    @param problem why there is no hierarchy
    /// BORROW (return): the hierarchy, of the scene, or null; never deleted by the caller
    */
    static const BinnedSahHierarchy *collectFaces(
        const Scene &scene, PlanarFaceTable &faces, java::ArrayList<int> &faceIndices,
        java::ArrayList<double> &bounds, java::String &problem);
    const VulkanGeometryTables &getTables() const;
    /**
    The padded boxes of SceneQuery of the faces, in the order of the table:
    minimum x, y, z, then maximum x, y, z of each face
    */
    const java::ArrayList<double> &getFaceBounds() const;
    int getNumberOfFaces() const;
    const java::String &getProblem() const;
};

#endif
