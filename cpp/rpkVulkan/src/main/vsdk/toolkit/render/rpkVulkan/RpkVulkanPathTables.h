#ifndef __RPK_VULKAN_PATH_TABLES__
#define __RPK_VULKAN_PATH_TABLES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
What the path tracers of rpkBase on the device (the stochastic raytracer and
the bidirectional path tracer) read of the scene, as the shading tables of
etc/vulkanShaders/renderPark/stochasticRaytracingTables.glsl: a header that
each raytracer fills with its options, the lights of its LightList, then for
each face of the face table (RpkVulkanSceneTables, in its order) its
material, vertices, normals, Jacobian, area, twin and light densities, then
the Phong materials (phongScattering.glsl). A raytracer can append its own
numbers after the materials.

The device has scenes without background, textures or transmission:
`isSupportedScene` refuses the others.
*/
class RpkVulkanPathTables final {
  private:
    // The layout constants of stochasticRaytracingTables.glsl and
    // phongScattering.glsl
    static const int SHARED_HEADER_INTEGERS = 14;
    static const int LIGHTS = 10;
    static const int LIGHT_LIST = 11;
    static const int FACE_INTEGERS = 12;
    static const int MATERIAL_NUMBERS = 13;
    static const int FACE_VERTICES = 4;
    static const int PHONG_NUMBERS = 15;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    java::ArrayList<const PhongMaterial *> materials;
    java::ArrayList<const Patch *> lights;
    double totalFlux;
    java::String problem;

    static double averageOf(const ColorRgb &color);
    void addVector(const Vector3Dd &vector);
    void addColor(const ColorRgb &color);
    int materialIndex(const PhongMaterial *materialRef);
    void addMaterial(const PhongMaterial &material);
    double lightPointDensity(const Patch &patch, bool lightsByFlux) const;

  public:
    RpkVulkanPathTables();

    /**
    StratifiedSampling2D::getNumberOfDivisions of VITRAL (private there): the
    strata of `samples` samples, divisions1 along x
    */
    static void getNumberOfDivisions(int samples, int *divisions1Ref, int *divisions2Ref);

    /**
    LightList::LightList: the weight of a light, its average diffuse emittance
    times its area
    */
    static double lightFlux(const Patch &light);

    /**
    @param methodName the raytracer, for the message of `getProblem`
    @return false, with `getProblem`, when the scene has a background, a
    texture or a transmitting material
    */
    bool isSupportedScene(const Scene &scene, const char *methodName);

    /**
    Builds the tables of `scene`, with a header of `headerIntegers` integers
    (at least the shared ones) that the raytracer fills with
    `setHeaderInteger`.
    @param lightsByFlux the density of the light point of each face:
    UniformLightSampler::evalPDF with the units of all the lights active
    (false), or choosing the light by its flux (true)
    */
    void build(const Scene &scene, int headerIntegers, bool lightsByFlux);
    void setHeaderInteger(int index, int32_t value);
    void addNumber(double value);
    void addNumber(const Vector3Dd &vector);
    int getNumberCount() const;
    int getNumberOfLights() const;
    /// BORROW (return): a light of the scene; valid while the scene lives.
    const Patch *getLight(int index) const;
    /** The sum of the flux of the lights (LightList's WeightedChoice total) */
    double getTotalFlux() const;
    const java::ArrayList<double> &getNumbers() const;
    const java::ArrayList<int32_t> &getIntegers() const;
    const java::String &getProblem() const;
    java::String describe() const;
};

#endif
