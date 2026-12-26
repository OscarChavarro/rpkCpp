#include <cmath>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/geometry/elements/PatchRadiometry.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanPathTables.h"

RpkVulkanPathTables::RpkVulkanPathTables():
    numbers(), integers(), materials(), lights(), totalFlux(0.0), problem()
{
}

void
RpkVulkanPathTables::getNumberOfDivisions(const int samples, int *divisions1Ref, int *divisions2Ref) {
    if ( samples <= 0 ) {
        *divisions1Ref = 0;
        *divisions2Ref = 0;
        return;
    }
    *divisions1Ref = static_cast<int>(java::Math::ceil(java::Math::sqrt(static_cast<double>(samples))));
    *divisions2Ref = samples / (*divisions1Ref);
    while ( (*divisions1Ref) * (*divisions2Ref) != samples && (*divisions1Ref) > 1 ) {
        (*divisions1Ref)--;
        *divisions2Ref = samples / (*divisions1Ref);
    }
}

double
RpkVulkanPathTables::lightFlux(const Patch &light) {
    return PatchRadiometry::averageEmittance(&light, ScatteringComponent::DIFFUSE).average() * light.getArea();
}

/** The averageOf of PhongMaterial and PhongLobe */
double
RpkVulkanPathTables::averageOf(const ColorRgb &color) {
    return (color.getR() + color.getG() + color.getB()) / 3.0;
}

void
RpkVulkanPathTables::addVector(const Vector3Dd &vector) {
    numbers.add(vector.x());
    numbers.add(vector.y());
    numbers.add(vector.z());
}

void
RpkVulkanPathTables::addColor(const ColorRgb &color) {
    numbers.add(color.getR());
    numbers.add(color.getG());
    numbers.add(color.getB());
}

/** The index of a material in the material list, or -1 without one */
int
RpkVulkanPathTables::materialIndex(const PhongMaterial *materialRef) {
    if ( materialRef == nullptr ) {
        return -1;
    }
    for ( int i = 0; i < materials.size(); i++ ) {
        if ( materials.get(i) == materialRef ) {
            return i;
        }
    }
    materials.add(materialRef);
    return (int)materials.size() - 1;
}

/** A material in the order of PHONG_* of phongScattering.glsl */
void
RpkVulkanPathTables::addMaterial(const PhongMaterial &material) {
    /// BORROW: lobes of `material`; valid in this function; never deleted here.
    const PhongLobe *emissionRef = material.getEmission();
    const PhongLobe *reflectionRef = material.getReflection();
    numbers.add(material.hasEmission() ? 1.0 : 0.0);
    // PhongMaterial::emissionEvaluate
    const double toRadiance = 1.00 / static_cast<double>(M_PI);
    if ( emissionRef != nullptr ) {
        numbers.add(0.0 + toRadiance * emissionRef->getDiffuse().getR());
        numbers.add(0.0 + toRadiance * emissionRef->getDiffuse().getG());
        numbers.add(0.0 + toRadiance * emissionRef->getDiffuse().getB());
    } else {
        addColor(ColorRgb(0.0, 0.0, 0.0));
    }
    if ( reflectionRef == nullptr ) {
        for ( int i = 0; i < PHONG_NUMBERS - 4; i++ ) {
            numbers.add(0.0);
        }
        return;
    }
    numbers.add(1.0);
    addColor(reflectionRef->getDiffuse());
    numbers.add(averageOf(reflectionRef->getDiffuse()));
    addColor(reflectionRef->getNonDiffuse());
    numbers.add(averageOf(reflectionRef->getNonDiffuse()));
    numbers.add(reflectionRef->getExponent());
    // PhongMaterial::samplingProbabilities
    numbers.add(averageOf(reflectionRef->integrated(
        ScatteringComponent::reflectionComponents(ScatteringComponent::SCATTERING_ALL))));
}

/**
UniformLightSampler::evalPDF of a point of `patch`: with the units of all the
lights active, or choosing the light by its flux (LightList::evalPdf)
*/
double
RpkVulkanPathTables::lightPointDensity(const Patch &patch, const bool lightsByFlux) const {
    double pdf = 1.0;
    if ( lightsByFlux ) {
        if ( totalFlux < Numeric::EPSILON ) {
            return 0.0;
        }
        const ColorRgb color = PatchRadiometry::averageEmittance(&patch, ScatteringComponent::DIFFUSE);
        pdf = color.average() * patch.getArea() / totalFlux;
    }
    return pdf >= Numeric::EPSILON && patch.getArea() > Numeric::EPSILON ? pdf / patch.getArea() : 0.0;
}

bool
RpkVulkanPathTables::isSupportedScene(const Scene &scene, const char *methodName) {
    if ( scene.background != nullptr ) {
        problem = java::String::format("%s on the device needs a scene without background", methodName);
        return false;
    }
    for ( int i = 0; i < scene.getNumberOfFaces(); i++ ) {
        /// BORROW: material of a face; valid in this function; never deleted here.
        const PhongMaterial *materialRef = scene.getFace(i)->getMaterial();
        if ( materialRef != nullptr && (materialRef->getTransmission() != nullptr || materialRef->getTexture() != nullptr) ) {
            problem = java::String::format(
                "%s on the device needs materials without transmission or texture", methodName);
            return false;
        }
    }
    return true;
}

void
RpkVulkanPathTables::build(const Scene &scene, const int headerIntegers, const bool lightsByFlux) {
    numbers.clear();
    integers.clear();
    materials.clear();
    lights.clear();
    totalFlux = 0.0;
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    const int numberOfFaces = preparedScene.getNumberOfPrimitives();

    // The position in the face table of each face of the scene
    java::ArrayList<int> positions;
    for ( int i = 0; i < scene.getNumberOfFaces(); i++ ) {
        positions.add(-1);
    }
    for ( int i = 0; i < numberOfFaces; i++ ) {
        positions.set(preparedScene.getPrimitiveAt(i), i);
    }

    const int header = headerIntegers > SHARED_HEADER_INTEGERS ? headerIntegers : SHARED_HEADER_INTEGERS;
    for ( int i = 0; i < header; i++ ) {
        integers.add(0);
    }

    // The lights of LightList (without virtual patches: no background), and
    // the total of the WeightedChoice of their flux
    integers.set(LIGHT_LIST, (int32_t)integers.size());
    for ( int i = 0; scene.lightSourcePatchList != nullptr && i < scene.lightSourcePatchList->size(); i++ ) {
        /// BORROW: element of the light list; valid in this function; never deleted here.
        const Patch *lightRef = scene.lightSourcePatchList->get(i);
        if ( !lightRef->hasZeroVertices() && lightRef->getMaterial() != nullptr &&
             lightRef->getMaterial()->hasEmission() ) {
            integers.add(positions.get(lightRef->getFaceIndex()));
            lights.add(lightRef);
            totalFlux += lightFlux(*lightRef);
        }
    }
    integers.set(LIGHTS, (int32_t)lights.size());

    numbers.add(Numeric::EPSILON);
    const CameraRaySampler raySampler(*scene.camera);
    numbers.add(raySampler.getViewPlaneWidth() / raySampler.getViewportXSize());
    numbers.add(raySampler.getViewPlaneHeight() / raySampler.getViewportYSize());

    integers.set(FACE_INTEGERS, (int32_t)integers.size());
    for ( int i = 0; i < numberOfFaces; i++ ) {
        /// BORROW: a face of the scene; valid in this function; never deleted here.
        const Patch *patch = scene.getFace(preparedScene.getPrimitiveAt(i));
        const PlanarFace &face = patch->getFace();
        /// BORROW: result of `getVertices`; valid in this function; never deleted here.
        RpkVertex *const *verticesRef = patch->getVertices();
        bool vertexNormals = true;
        for ( int k = 0; k < face.getNumberOfVertices(); k++ ) {
            vertexNormals = vertexNormals && verticesRef[k]->normal != nullptr;
        }
        integers.add(materialIndex(patch->getMaterial()));
        integers.add(vertexNormals ? 1 : 0);
        integers.add(patch->getTwin() != nullptr ? positions.get(patch->getTwin()->getFaceIndex()) : -1);
        for ( int k = 0; k < FACE_VERTICES; k++ ) {
            addVector(k < face.getNumberOfVertices() ? face.getPosition(k) : Vector3Dd(0.0, 0.0, 0.0));
        }
        for ( int k = 0; k < FACE_VERTICES; k++ ) {
            addVector(vertexNormals && k < face.getNumberOfVertices() ? *verticesRef[k]->normal
                : Vector3Dd(0.0, 0.0, 0.0));
        }
        addVector(face.getNormal());
        numbers.add(face.hasJacobian() ? 1.0 : 0.0);
        numbers.add(face.getJacobianA());
        numbers.add(face.getJacobianB());
        numbers.add(face.getJacobianC());
        numbers.add(face.getArea());
        // UniformLightSampler::sample: the density of a point of the light
        numbers.add(1.0 / patch->getArea());
        numbers.add(lightPointDensity(*patch, lightsByFlux));
    }

    integers.set(MATERIAL_NUMBERS, (int32_t)numbers.size());
    for ( int i = 0; i < materials.size(); i++ ) {
        addMaterial(*materials.get(i));
    }
}

void
RpkVulkanPathTables::setHeaderInteger(const int index, const int32_t value) {
    integers.set(index, value);
}

void
RpkVulkanPathTables::addNumber(const double value) {
    numbers.add(value);
}

void
RpkVulkanPathTables::addNumber(const Vector3Dd &vector) {
    addVector(vector);
}

int
RpkVulkanPathTables::getNumberCount() const {
    return (int)numbers.size();
}

int
RpkVulkanPathTables::getNumberOfLights() const {
    return (int)lights.size();
}

const Patch *
RpkVulkanPathTables::getLight(const int index) const {
    return lights.get(index);
}

double
RpkVulkanPathTables::getTotalFlux() const {
    return totalFlux;
}

const java::ArrayList<double> &
RpkVulkanPathTables::getNumbers() const {
    return numbers;
}

const java::ArrayList<int32_t> &
RpkVulkanPathTables::getIntegers() const {
    return integers;
}

const java::String &
RpkVulkanPathTables::getProblem() const {
    return problem;
}

java::String
RpkVulkanPathTables::describe() const {
    return java::String::format("%d lights, %d materials", (int)lights.size(), (int)materials.size());
}
