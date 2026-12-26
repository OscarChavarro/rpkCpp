#ifndef __RPK_VULKAN_PHOTON_TABLES__
#define __RPK_VULKAN_PHOTON_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanRadianceTables.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
The global photon map of a photon map solution as the shading tables of
etc/vulkanShaders/renderPark/photonRadiance.glsl: the faces of the face table
(in its order) with their shading normals and materials, and the balanced
kd-tree of the photons with their precomputed irradiance (the layout is in
the shader).
*/
class RpkVulkanPhotonTables final : public RpkVulkanRadianceTables {
  private:
    // The layout constants of photonRadiance.glsl
    static const int HEADER_INTEGERS = 10;
    static const int UNBALANCED_STACK_SIZE = 128;
    static const int FACE_VERTICES = 4;
    static const int ESTIMATE_CAPACITY = 256;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    java::ArrayList<const PhongMaterial *> materials; // Not owned
    int numberOfPhotons;
    java::String problem;

    void addVector(const Vector3Dd &vector);
    void addColor(const ColorRgb &color);
    void addLobe(const PhongLobe *lobeRef);
    int materialIndex(const PhongMaterial *materialRef, double epsilon);
    template<typename T>
    void addPhoton(const T *photonRef, bool irradiance);
    template<typename T>
    void addNodes(const KDTree<T> &tree, bool irradiance);
    template<typename T>
    bool addUnbalancedNodes(const KDTree<T> &tree, bool irradiance);

  public:
    RpkVulkanPhotonTables();

    /**
    @param scene the scene of the face table (RpkVulkanSceneTables)
    @return false, with getProblem, when the device cannot evaluate this map
    */
    bool build(const Scene &scene, const PhotonMapRadianceMethod &radianceMethod, double epsilon);
    const java::String &getProblem() const;
    int getRadianceMethod() const final;
    const java::ArrayList<double> &getNumbers() const final;
    const java::ArrayList<int32_t> &getIntegers() const final;
    java::String describe() const final;
};

#endif
