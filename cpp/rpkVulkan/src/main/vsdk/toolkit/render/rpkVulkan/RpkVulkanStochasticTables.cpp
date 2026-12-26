#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Mcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanStochasticTables.h"

RpkVulkanStochasticTables::RpkVulkanStochasticTables(): numbers(), integers(), numberOfElements(0)
{
}

void
RpkVulkanStochasticTables::addColor(const ColorRgb &color) {
    numbers.add(color.getR());
    numbers.add(color.getG());
    numbers.add(color.getB());
}

/**
The values of Mcrad::monteCarloRadiosityGetRadiance at a leaf, in the order
of LEAF_* of stochasticRadiance.glsl
*/
void
RpkVulkanStochasticTables::addLeafBlock(const StochasticRadiosityElement *leafRef) {
    addColor(leafRef->getRd());
    addColor(leafRef->sourceRad);
    addColor(leafRef->getEd());
    addColor(StochasticRadiosityElement::stochasticRadiosityElementDisplayRadiance(leafRef));
    for ( int i = 0; i < ELEMENT_VERTICES; i++ ) {
        addColor(i < leafRef->numberOfVertices
            ? StochasticRadiosityElement::vertexRadiance(leafRef->vertices[i]) : ColorRgb(0.0, 0.0, 0.0));
    }
    for ( int i = 0; i < ELEMENT_VERTICES; i++ ) {
        addColor(i < leafRef->numberOfVertices
            ? Mcrad::vertexReflectance(leafRef->vertices[i]) : ColorRgb(0.0, 0.0, 0.0));
    }
    /// BORROW: result of `getRadiance`; valid in this function; never deleted here.
    const ColorRgb *coefficientsRef = leafRef->getRadiance();
    for ( int i = 0; i < leafRef->basis->size; i++ ) {
        addColor(coefficientsRef[i]);
    }
}

/**
Fills the record of an element, which is already in the table, and appends
the records of its regular sub-elements, or its leaf block
*/
void
RpkVulkanStochasticTables::addElementsBelow(const int record, const StochasticRadiosityElement *elementRef) {
    numberOfElements++;
    integers.set(record + 1, elementRef->basis->size);
    /// BORROW: result of `getRegularSubElements`; valid in this function; never deleted here.
    RpkElement **subElementsRef = elementRef->getRegularSubElements();
    if ( subElementsRef == nullptr ) {
        integers.set(record, -1);
        integers.set(record + 2, (int32_t)numbers.size());
        addLeafBlock(elementRef);
        return;
    }
    integers.set(record + 2, -1);
    const int first = (int)integers.size();
    integers.set(record, first);
    for ( int i = 0; i < REGULAR_SUB_ELEMENTS * ELEMENT_INTEGERS; i++ ) {
        integers.add(0);
    }
    for ( int i = 0; i < REGULAR_SUB_ELEMENTS; i++ ) {
        addElementsBelow(first + ELEMENT_INTEGERS * i, static_cast<const StochasticRadiosityElement *>(subElementsRef[i]));
    }
}

void
RpkVulkanStochasticTables::build(const Scene &scene, const double epsilon) {
    numbers.clear();
    integers.clear();
    numberOfElements = 0;
    const StochasticRelaxation &state = StochasticRelaxation::activeState();
    integers.add(state.show != WhatToShow::SHOW_INDIRECT_RADIANCE ? 1 : 0);
    integers.add(state.indirectOnly || state.doNonDiffuseFirstShot ? 1 : 0);
    integers.add(state.doNonDiffuseFirstShot ? 1 : 0);
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    const int numberOfFaces = preparedScene.getNumberOfPrimitives();
    for ( int i = 0; i < numberOfFaces; i++ ) {
        integers.add(0);
    }
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const Patch *patch = scene.getFace(preparedScene.getPrimitiveAt(i));
        // The reflectance of the material does not depend on the point
        addColor(Mcrad::monteCarloRadiosityDiffuseReflectanceAtPoint(patch, 0.5, 0.5, epsilon));
    }
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const Patch *patch = scene.getFace(preparedScene.getPrimitiveAt(i));
        const int record = (int)integers.size();
        for ( int k = 0; k < ELEMENT_INTEGERS; k++ ) {
            integers.add(0);
        }
        integers.set(HEADER_INTEGERS + i, record);
        addElementsBelow(record, McradP::topLevelStochasticRadiosityElement(patch));
    }
}

int
RpkVulkanStochasticTables::getRadianceMethod() const {
    return STOCHASTIC_RELAXATION;
}

const java::ArrayList<double> &
RpkVulkanStochasticTables::getNumbers() const {
    return numbers;
}

const java::ArrayList<int32_t> &
RpkVulkanStochasticTables::getIntegers() const {
    return integers;
}

java::String
RpkVulkanStochasticTables::describe() const {
    return java::String::format("%d stochastic relaxation elements", numberOfElements);
}
