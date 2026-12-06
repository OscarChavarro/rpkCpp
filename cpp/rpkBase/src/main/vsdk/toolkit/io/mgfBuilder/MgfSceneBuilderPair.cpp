#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilderPair.h"

MgfSceneBuilderPair::MgfSceneBuilderPair(MgfSceneBuilder *inPrimary, MgfSceneBuilder *inSecondary):
    primary(inPrimary),
    secondary(inSecondary)
{
}

MgfSceneBuilderPair::~MgfSceneBuilderPair() {
}

int
MgfSceneBuilderPair::defineMaterial(const MgfMaterialDefinition *definition) {
    const int result = primary->defineMaterial(definition);
    secondary->defineMaterial(definition);
    return result;
}

void
MgfSceneBuilderPair::selectMaterial(int materialHandle) {
    primary->selectMaterial(materialHandle);
    secondary->selectMaterial(materialHandle);
}

void
MgfSceneBuilderPair::beginSurface() {
    primary->beginSurface();
    secondary->beginSurface();
}

bool
MgfSceneBuilderPair::endSurface(const java::String &objectName) {
    const bool result = primary->endSurface(objectName);
    secondary->endSurface(objectName);
    return result;
}

bool
MgfSceneBuilderPair::beginObject() {
    const bool result = primary->beginObject();
    secondary->beginObject();
    return result;
}

int
MgfSceneBuilderPair::endObject() {
    const int result = primary->endObject();
    secondary->endObject();
    return result;
}

void
MgfSceneBuilderPair::beginScene() {
    primary->beginScene();
    secondary->beginScene();
}

void
MgfSceneBuilderPair::endScene() {
    primary->endScene();
    secondary->endScene();
}

int
MgfSceneBuilderPair::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    const int result = primary->addVertex(point, normal);
    secondary->addVertex(point, normal);
    return result;
}

void
MgfSceneBuilderPair::addBackVertex(int vertexHandle) {
    primary->addBackVertex(vertexHandle);
    secondary->addBackVertex(vertexHandle);
}

void
MgfSceneBuilderPair::addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) {
    primary->addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
    secondary->addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
}
