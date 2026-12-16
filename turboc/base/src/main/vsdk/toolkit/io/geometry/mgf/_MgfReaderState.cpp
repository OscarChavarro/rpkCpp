#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

_MgfReaderState::_MgfReaderState(const MgfReaderConfiguration &inConfiguration, MgfIncludeResolver *includes, MgfSceneBuilder *builder):
    configuration(inConfiguration),
    inputs(includes),
    geometry(builder),
    materialSelection(inConfiguration.getInitialMaterialName(), inConfiguration.isInitialMaterialSided()),
    colors(),
    materials(),
    vertices(),
    objects(),
    transforms()
{
}

const MgfReaderConfiguration &
_MgfReaderState::getConfiguration() const {
    return configuration;
}

_MgfInputStack &
_MgfReaderState::getInputs() {
    return inputs;
}

const _MgfInputStack &
_MgfReaderState::getInputs() const {
    return inputs;
}

_MgfGeometryAssembly &
_MgfReaderState::getGeometry() {
    return geometry;
}

const _MgfGeometryAssembly &
_MgfReaderState::getGeometry() const {
    return geometry;
}

_MgfMaterialSelection &
_MgfReaderState::getMaterialSelection() {
    return materialSelection;
}

const _MgfMaterialSelection &
_MgfReaderState::getMaterialSelection() const {
    return materialSelection;
}

_MgfColorRegistry &
_MgfReaderState::getColors() {
    return colors;
}

const _MgfColorRegistry &
_MgfReaderState::getColors() const {
    return colors;
}

_MgfMaterialRegistry &
_MgfReaderState::getMaterials() {
    return materials;
}

const _MgfMaterialRegistry &
_MgfReaderState::getMaterials() const {
    return materials;
}

_MgfVertexRegistry &
_MgfReaderState::getVertices() {
    return vertices;
}

const _MgfVertexRegistry &
_MgfReaderState::getVertices() const {
    return vertices;
}

_MgfObjectContexts &
_MgfReaderState::getObjects() {
    return objects;
}

const _MgfObjectContexts &
_MgfReaderState::getObjects() const {
    return objects;
}

_MgfTransformStack &
_MgfReaderState::getTransforms() {
    return transforms;
}

const _MgfTransformStack &
_MgfReaderState::getTransforms() const {
    return transforms;
}

void
_MgfReaderState::warning(const char *message) {
    const _MgfInput *input = inputs.getCurrent();
    // C++ port note: no String::format: the message is concatenated
    Logger::reportMessage("_MgfEntityControl", Logger::WARNING, "", input->getFileName() + " line " + String::valueOf(input->getLineNumber()) + ": " + message);
}
