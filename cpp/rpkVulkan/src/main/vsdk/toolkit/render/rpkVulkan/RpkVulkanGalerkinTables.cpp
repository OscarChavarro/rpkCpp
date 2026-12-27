#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanGalerkinTables.h"

RpkVulkanGalerkinTables::RpkVulkanGalerkinTables():
    numbers(), integers(), numberOfElements(0), firstDeviceNumber(0), deviceStride(0), deviceNumbers(0)
{
}

/**
Fills the record of an element, which is already in the table, and appends
the records of its regular sub-elements and its coefficients
*/
void
RpkVulkanGalerkinTables::addElementsBelow(const int record, const GalerkinElement *elementRef) {
    numberOfElements++;
    const int basisSize = elementRef->getBasisSize();
    /// BORROW: result of `getRadiance`; valid in this function; never deleted here.
    const ColorRgb *coefficientsRef = elementRef->getRadiance();
    integers.set(record + 1, basisSize);
    if ( coefficientsRef == nullptr ) {
        integers.set(record + 2, -1);
    } else if ( deviceStride > 0 ) {
        integers.set(record + 2, (int32_t)(firstDeviceNumber + (long int)deviceStride * elementRef->getNumber()));
    } else {
        integers.set(record + 2, (int32_t)numbers.size());
        for ( int i = 0; i < basisSize; i++ ) {
            numbers.add(coefficientsRef[i].getR());
            numbers.add(coefficientsRef[i].getG());
            numbers.add(coefficientsRef[i].getB());
        }
    }
    /// BORROW: result of `getRegularSubElements`; valid in this function; never deleted here.
    GalerkinElement **subElementsRef = elementRef->getRegularSubElements();
    if ( subElementsRef == nullptr ) {
        integers.set(record, -1);
        return;
    }
    const int first = (int)integers.size();
    integers.set(record, first);
    for ( int i = 0; i < REGULAR_SUB_ELEMENTS * ELEMENT_INTEGERS; i++ ) {
        integers.add(0);
    }
    for ( int i = 0; i < REGULAR_SUB_ELEMENTS; i++ ) {
        addElementsBelow(first + ELEMENT_INTEGERS * i, subElementsRef[i]);
    }
}

void
RpkVulkanGalerkinTables::build(
    const Scene &scene,
    const GalerkinSolver &solver,
    const VulkanLightTransport *transportRef)
{
    numbers.clear();
    integers.clear();
    numberOfElements = 0;
    deviceStride = transportRef != nullptr ? transportRef->getRadianceStride() : 0;
    deviceNumbers = transportRef != nullptr ? (long int)deviceStride * transportRef->getNumberOfElements() : 0;
    /// BORROW: result of `getState`; valid in this function; never deleted here.
    const GalerkinState *stateRef = solver.getState();
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    const int numberOfFaces = preparedScene.getNumberOfPrimitives();
    for ( int i = 0; i < FACE_INTEGERS * numberOfFaces; i++ ) {
        integers.add(0);
    }
    const bool useAmbient = stateRef->getUseAmbientRadiance() != 0;
    const ColorRgb &ambient = stateRef->getAmbientRadiance();
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const int faceIndex = scene.getFace(preparedScene.getPrimitiveAt(i))->getFaceIndex();
        const PlanarFace &face = stateRef->getFaces()->getFace(faceIndex);
        /// BORROW: result of `fromFaceIndex`; valid in this function; never deleted here.
        const GalerkinElement *topRef = GalerkinElement::fromFaceIndex(stateRef, faceIndex);
        // As GalerkinSolver::radianceAt
        const ColorRgb &reflectivity = topRef->getRd();
        numbers.add(face.hasJacobian() ? face.getJacobianA() : 0.0);
        numbers.add(face.hasJacobian() ? face.getJacobianB() : 0.0);
        numbers.add(face.hasJacobian() ? face.getJacobianC() : 0.0);
        numbers.add(face.getArea());
        numbers.add(useAmbient ? reflectivity.getR() * ambient.getR() : 0.0);
        numbers.add(useAmbient ? reflectivity.getG() * ambient.getG() : 0.0);
        numbers.add(useAmbient ? reflectivity.getB() * ambient.getB() : 0.0);
        integers.set(FACE_INTEGERS * i + 1, face.hasJacobian() ? 1 : 0);
        integers.set(FACE_INTEGERS * i + 2, useAmbient ? 1 : 0);
    }
    // The coefficients of the host go after the faces too
    firstDeviceNumber = numbers.size();
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const int faceIndex = scene.getFace(preparedScene.getPrimitiveAt(i))->getFaceIndex();
        const int record = (int)integers.size();
        for ( int k = 0; k < ELEMENT_INTEGERS; k++ ) {
            integers.add(0);
        }
        integers.set(FACE_INTEGERS * i, record);
        addElementsBelow(record, GalerkinElement::fromFaceIndex(stateRef, faceIndex));
    }
}

const java::ArrayList<double> &
RpkVulkanGalerkinTables::getNumbers() const {
    return numbers;
}

const java::ArrayList<int32_t> &
RpkVulkanGalerkinTables::getIntegers() const {
    return integers;
}

int
RpkVulkanGalerkinTables::getRadianceMethod() const {
    return GALERKIN;
}

long int
RpkVulkanGalerkinTables::getDeviceNumbers() const {
    return deviceNumbers;
}

java::String
RpkVulkanGalerkinTables::describe() const {
    return java::String::format(
        "%d Galerkin elements%s", numberOfElements, deviceStride > 0 ? " of the solution on the device" : "");
}
