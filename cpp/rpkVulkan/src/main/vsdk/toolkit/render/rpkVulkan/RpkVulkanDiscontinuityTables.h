#ifndef __RPK_VULKAN_DISCONTINUITY_TABLES__
#define __RPK_VULKAN_DISCONTINUITY_TABLES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRadianceTables.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
A discontinuity meshing solution as the shading tables of
etc/vulkanShaders/renderPark/discontinuityRadiance.glsl: for each face of the
face table (in its order), the frame of its mesh, its element hierarchy and,
with smooth shading, its local mesh (the layout is in the shader).
*/
class RpkVulkanDiscontinuityTables final : public RpkVulkanRadianceTables {
  private:
    static const int FACE_VERTICES = 4;
    static const int FACE_RECORD_INTEGERS = 3;
    static const int ELEMENT_RECORD_INTEGERS = 2;
    static const int LOCAL_MESH_INTEGERS = 6;
    static const int QUADRATIC_TRIANGLE_NODES = 6;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    int numberOfElements;
    int numberOfTriangles;

    void addVector(const Vector3Dd &vector);
    void addColor(const ColorRgb &color);
    int addFace(const Patch &patch, const PatchMesh &mesh, bool smoothShading);
    int addElement(const TriangleElement *elementRef);
    int addLocalMesh(const LocalMesh &localMesh);

  public:
    RpkVulkanDiscontinuityTables();

    /**
    @param scene the scene of the face table (RpkVulkanSceneTables)
    @param smoothShading whether the local meshes are built and taken
    */
    void build(const Scene &scene, const DiscontinuityMeshingRadianceMethod &radianceMethod, bool smoothShading);
    int getRadianceMethod() const final;
    const java::ArrayList<double> &getNumbers() const final;
    const java::ArrayList<int32_t> &getIntegers() const final;
    java::String describe() const final;
};

#endif
