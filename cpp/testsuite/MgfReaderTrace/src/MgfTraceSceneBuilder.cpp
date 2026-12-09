#include "MgfTraceSceneBuilder.h"

MgfTraceSceneBuilder::MgfTraceSceneBuilder(MgfSceneBuilder *inTarget, FILE *inOutput):
    target(inTarget),
    output(inOutput),
    converter()
{
}

void
MgfTraceSceneBuilder::writeLobe(const char *label, const PhongLobe *lobe) {
    if ( lobe == nullptr ) {
        std::fprintf(output, " %s=none", label);
        return;
    }
    const ColorRgb &d = lobe->getDiffuse();
    const ColorRgb &s = lobe->getNonDiffuse();
    std::fprintf(output, " %s=(%a %a %a | %a %a %a | %a)", label,
        d.getR(), d.getG(), d.getB(), s.getR(), s.getG(), s.getB(), lobe->getExponent());
}

/**
A component: value, roughness, the representations the color was given in,
and its (x, y), efficacy and spectrum, all computed
*/
void
MgfTraceSceneBuilder::writeComponent(const char *label, const MgfMaterialComponent &component) {
    const MgfColor &given = component.getColor();
    const MgfColor color = given.withRepresentation(MgfColor::XY_IS_SET | MgfColor::SPECTRUM_IS_SET | MgfColor::EFFICACY_IS_SET);
    std::fprintf(output, " %s=(%a %a | flags=%o xy=(%a %a) eff=%a spectrum=", label,
        component.getValue(), component.getRoughness(), given.getFlags(), color.getChromaticityX(), color.getChromaticityY(), color.getEfficacyInLumensPerWatt());
    for ( int i = 0; i < MgfColor::NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
        std::fprintf(output, "%s%d", i == 0 ? "" : ",", color.getSample(i));
    }
    std::fprintf(output, ")");
}

void
MgfTraceSceneBuilder::writeRecord(const MgfMaterialDefinition *definition) {
    const MgfMaterial &material = definition->getMaterial();
    std::fprintf(output, "materialRecord '%s' sides=%d ir=(%a %a)", definition->getName().c_str(),
        material.isSided() ? 1 : 2, material.getRefractionIndexReal(), material.getRefractionIndexImaginary());
    writeComponent("rd", material.getDiffuseReflection());
    writeComponent("td", material.getDiffuseTransmission());
    writeComponent("ed", material.getDiffuseEmission());
    writeComponent("rs", material.getSpecularReflection());
    writeComponent("ts", material.getSpecularTransmission());
    std::fprintf(output, "\n");
}

int
MgfTraceSceneBuilder::defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings) {
    const int handle = target->defineMaterial(definition, warnings);
    writeRecord(definition);
    const PhongMaterial *material = converter.convert(definition, nullptr);
    std::fprintf(output, "defineMaterial '%s'", definition->getName().c_str());
    writeLobe("emission", material->getEmission());
    writeLobe("reflection", material->getReflection());
    writeLobe("transmission", material->getTransmission());
    std::fprintf(output, " ir=(%a %a) sided=%d -> %d\n",
        material->getStoredRefractionIndexReal(), material->getStoredRefractionIndexImaginary(),
        definition->isSided() ? 1 : 0, handle);
    delete material;
    return handle;
}

void
MgfTraceSceneBuilder::selectMaterial(int materialHandle) {
    std::fprintf(output, "selectMaterial %d\n", materialHandle);
    target->selectMaterial(materialHandle);
}

void
MgfTraceSceneBuilder::beginSurface() {
    std::fprintf(output, "beginSurface\n");
    target->beginSurface();
}

bool
MgfTraceSceneBuilder::endSurface(const java::String &objectName) {
    const bool kept = target->endSurface(objectName);
    std::fprintf(output, "endSurface '%s' -> %d\n", objectName.c_str(), kept ? 1 : 0);
    return kept;
}

bool
MgfTraceSceneBuilder::beginObject() {
    const bool opened = target->beginObject();
    std::fprintf(output, "beginObject -> %d\n", opened ? 1 : 0);
    return opened;
}

int
MgfTraceSceneBuilder::endObject() {
    const int result = target->endObject();
    std::fprintf(output, "endObject -> %d\n", result);
    return result;
}

void
MgfTraceSceneBuilder::beginScene() {
    std::fprintf(output, "beginScene\n");
    target->beginScene();
}

void
MgfTraceSceneBuilder::endScene() {
    std::fprintf(output, "endScene\n");
    target->endScene();
}

int
MgfTraceSceneBuilder::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    const int handle = target->addVertex(point, normal);
    std::fprintf(output, "addVertex (%a %a %a)", point.x(), point.y(), point.z());
    if ( normal != nullptr ) {
        std::fprintf(output, " n=(%a %a %a)", normal->x(), normal->y(), normal->z());
    }
    std::fprintf(output, " -> %d\n", handle);
    return handle;
}

void
MgfTraceSceneBuilder::addBackVertex(int vertexHandle) {
    std::fprintf(output, "addBackVertex %d\n", vertexHandle);
    target->addBackVertex(vertexHandle);
}

void
MgfTraceSceneBuilder::addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) {
    std::fprintf(output, "addFace");
    for ( int i = 0; i < numberOfVertices; i++ ) {
        std::fprintf(output, " %d", vertexHandles[i]);
    }
    std::fprintf(output, " reversed=%d back=%d\n", reversed ? 1 : 0, withBackFace ? 1 : 0);
    target->addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
}

MgfMaterialConverter &
MgfTraceSceneBuilder::getConverter() {
    return converter;
}
