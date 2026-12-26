#ifndef __RPK_VULKAN_SCENE_TABLES__
#define __RPK_VULKAN_SCENE_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
The scene of RenderPark as the tables of VITRAL's geometryTables.glsl, laid
out as etc/vulkanShaders/renderPark/sceneTables.glsl says: the camera, the
planar faces in the order of the leaves of the hierarchy of SceneQuery (each
as the row of VITRAL's PlanarFaceTable) and that hierarchy.
*/
class RpkVulkanSceneTables final {
  private:
    // CAMERA_NUMBERS, FACE_STRIDE and FACE_PLANE_VALUES of sceneTables.glsl
    static const int CAMERA_NUMBERS = 16;
    static const int FACE_STRIDE = 12;
    static const int FACE_VERTICES = 4;
    // Kinds of PlanarFaceTable: TRIANGLE_YZ and QUADRILATERAL_YZ
    static const int TRIANGLE_YZ = 0;
    static const int QUADRILATERAL_YZ = 3;

    VulkanGeometryTables tables;
    java::ArrayList<double> faceBounds;
    int numberOfFaces;
    java::String problem;

    void addCamera(const Camera &camera, double epsilon);
    void addFace(const PlanarFace &face);
    bool addFaces(const Scene &scene);

  public:
    RpkVulkanSceneTables();

    /**
    @return false, with `getProblem`, when the device cannot hold the scene
    */
    bool build(const Scene &scene, double epsilon);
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
