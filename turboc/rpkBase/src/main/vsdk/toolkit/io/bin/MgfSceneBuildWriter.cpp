#include <string.h>

#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/bin/MgfSceneBuildFormat.h"
#include "vsdk/toolkit/io/bin/MgfSceneBuildWriter.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialDefinition.h"

MgfSceneBuildWriter::MgfSceneBuildWriter():
    bytes(),
    numberOfMaterials(0),
    numberOfVertices(0),
    facesInSurface(0),
    geometriesPerLevel()
{
    FilePersistenceElement::writeBytes(bytes, MgfSceneBuildFormat::MAGIC, 16);
    FilePersistenceElement::writeInt32LE(bytes, (long)MgfSceneBuildFormat::VERSION);
}

MgfSceneBuildWriter::~MgfSceneBuildWriter() {
}

bool
MgfSceneBuildWriter::save(const char *fileName) const {
    FileOutputStream output(fileName);
    if ( !output.getFD().valid() ) {
        Logger::reportMessage("MgfSceneBuildWriter", Logger::ERROR, "MgfSceneBuildWriter::save", LoggerFormat::format("Could not open output file '%s'", fileName));
        return false;
    }
    try {
        output.write(bytes.toByteArray(), 0, bytes.size());
        output.close();
    }
    catch ( const IOException & ) {
        Logger::reportMessage("MgfSceneBuildWriter", Logger::ERROR, "MgfSceneBuildWriter::save", LoggerFormat::format("Could not write output file '%s'", fileName));
        return false;
    }
    return true;
}

void
MgfSceneBuildWriter::writeCall(int call) {
    FilePersistenceElement::writeByte(bytes, (unsigned char)call);
}

void
MgfSceneBuildWriter::writeFlag(bool value) {
    FilePersistenceElement::writeByte(bytes, value ? 1 : 0);
}

void
MgfSceneBuildWriter::writeDouble(double value) {
    FilePersistenceElement::writeDoubleLE(bytes, value);
}

void
MgfSceneBuildWriter::writeString(const String &text) {
    const char *characters = text.c_str();
    const int length = (int)strlen(characters);
    FilePersistenceElement::writeInt32LE(bytes, (long)length);
    FilePersistenceElement::writeBytes(bytes, (const unsigned char *)characters, length);
}

/**
Turboc port note: the specular color of the lobe is written where the C++
port writes the non-diffuse color of its PhongLobe
*/
void
MgfSceneBuildWriter::writeLobe(const MgfMaterialLobe *lobe) {
    writeFlag(lobe != NULL);
    if ( lobe == NULL ) {
        return;
    }
    const ColorRgb *diffuse = lobe->getDiffuse();
    const ColorRgb *specular = lobe->getSpecular();
    writeDouble(diffuse->getR());
    writeDouble(diffuse->getG());
    writeDouble(diffuse->getB());
    writeDouble(specular->getR());
    writeDouble(specular->getG());
    writeDouble(specular->getB());
    writeDouble(lobe->getExponent());
}

int
MgfSceneBuildWriter::defineMaterial(const MgfMaterialDefinition *definition) {
    writeCall(MgfSceneBuildFormat::CALL_DEFINE_MATERIAL);
    writeString(definition->getName());
    writeFlag(definition->isSided());
    writeLobe(definition->getEmission());
    writeLobe(definition->getReflection());
    writeLobe(definition->getTransmission());
    writeDouble(definition->getRefractionIndexReal());
    writeDouble(definition->getRefractionIndexImaginary());
    numberOfMaterials++;
    return numberOfMaterials - 1;
}

void
MgfSceneBuildWriter::selectMaterial(int materialHandle) {
    writeCall(MgfSceneBuildFormat::CALL_SELECT_MATERIAL);
    FilePersistenceElement::writeInt32LE(bytes, (long)materialHandle);
}

void
MgfSceneBuildWriter::beginSurface() {
    writeCall(MgfSceneBuildFormat::CALL_BEGIN_SURFACE);
    facesInSurface = 0;
}

bool
MgfSceneBuildWriter::endSurface(const String &objectName) {
    writeCall(MgfSceneBuildFormat::CALL_END_SURFACE);
    writeString(objectName);
    const bool kept = facesInSurface > 0;
    facesInSurface = 0;
    if ( kept && geometriesPerLevel.size() > 0 ) {
        const long top = geometriesPerLevel.size() - 1;
        geometriesPerLevel.set(top, geometriesPerLevel.get(top) + 1);
    }
    return kept;
}

bool
MgfSceneBuildWriter::beginObject() {
    writeCall(MgfSceneBuildFormat::CALL_BEGIN_OBJECT);
    geometriesPerLevel.add(0);
    return true;
}

int
MgfSceneBuildWriter::endObject() {
    writeCall(MgfSceneBuildFormat::CALL_END_OBJECT);
    if ( geometriesPerLevel.size() <= 1 ) {
        if ( geometriesPerLevel.size() == 1 ) {
            geometriesPerLevel.set(0, 0);
        }
        return OBJECT_STACK_UNDERFLOW;
    }
    const long top = geometriesPerLevel.size() - 1;
    const bool hadGeometry = geometriesPerLevel.get(top) > 0;
    geometriesPerLevel.remove(top);
    if ( !hadGeometry ) {
        return OBJECT_CLOSED_EMPTY;
    }
    geometriesPerLevel.set(top - 1, geometriesPerLevel.get(top - 1) + 1);
    return OBJECT_CLOSED_WITH_GEOMETRY;
}

void
MgfSceneBuildWriter::beginScene() {
    writeCall(MgfSceneBuildFormat::CALL_BEGIN_SCENE);
    geometriesPerLevel.clear();
    geometriesPerLevel.add(0);
}

void
MgfSceneBuildWriter::endScene() {
    writeCall(MgfSceneBuildFormat::CALL_END_SCENE);
}

int
MgfSceneBuildWriter::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    writeCall(MgfSceneBuildFormat::CALL_ADD_VERTEX);
    writeDouble(point.x());
    writeDouble(point.y());
    writeDouble(point.z());
    writeFlag(normal != NULL);
    if ( normal != NULL ) {
        writeDouble(normal->x());
        writeDouble(normal->y());
        writeDouble(normal->z());
    }
    numberOfVertices++;
    return numberOfVertices - 1;
}

void
MgfSceneBuildWriter::addBackVertex(int vertexHandle) {
    writeCall(MgfSceneBuildFormat::CALL_ADD_BACK_VERTEX);
    FilePersistenceElement::writeInt32LE(bytes, (long)vertexHandle);
}

void
MgfSceneBuildWriter::addFace(int numberOfFaceVertices, const int *vertexHandles, bool reversed, bool withBackFace) {
    writeCall(MgfSceneBuildFormat::CALL_ADD_FACE);
    FilePersistenceElement::writeByte(bytes, (unsigned char)numberOfFaceVertices);
    for ( int i = 0; i < numberOfFaceVertices; i++ ) {
        FilePersistenceElement::writeInt32LE(bytes, (long)vertexHandles[i]);
    }
    writeFlag(reversed);
    writeFlag(withBackFace);
    facesInSurface++;
}
