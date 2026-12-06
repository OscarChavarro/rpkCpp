#include <string.h>

#include "java/io/BufferedInputStream.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/bin/MgfSceneBuildFormat.h"
#include "vsdk/toolkit/io/bin/MgfSceneBuildReader.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialDefinition.h"

MgfSceneBuildReader::MgfSceneBuildReader(InputStream *inInput, const char *inFileName, MgfSceneBuilder *inBuilder):
    input(inInput),
    fileName(inFileName),
    builder(inBuilder),
    numberOfMaterials(0),
    numberOfVertices(0),
    numberOfCalls(0)
{
}

bool
MgfSceneBuildReader::readHeader(InputStream &input, const char *fileName, bool reportProblems) {
    unsigned char magic[16] = {0};
    if ( FilePersistenceElement::readBytesChecked(input, magic, 16) != PERSISTENCE_OK ) {
        if ( reportProblems ) {
            Logger::reportMessage("MgfSceneBuildReader", Logger::ERROR, "MgfSceneBuildReader::read", LoggerFormat::format("'%s' is too short for a scene build file", fileName));
        }
        return false;
    }
    if ( memcmp(magic, MgfSceneBuildFormat::MAGIC, 16) != 0 ) {
        if ( reportProblems ) {
            if ( memcmp(magic, MgfSceneBuildFormat::MODEL_SNAPSHOT_MAGIC, 16) == 0 ) {
                Logger::reportMessage("MgfSceneBuildReader", Logger::ERROR, "MgfSceneBuildReader::read", LoggerFormat::format("'%s' is a binary model of the former format (RPK_MGF_BIN_1), which is not read any more: write it again with -obf from its MGF file", fileName));
            } else {
                Logger::reportMessage("MgfSceneBuildReader", Logger::ERROR, "MgfSceneBuildReader::read", LoggerFormat::format("'%s' is not a scene build file", fileName));
            }
        }
        return false;
    }
    long version = 0;
    if ( FilePersistenceElement::readInt32LE(input, &version) != PERSISTENCE_OK
         || version != MgfSceneBuildFormat::VERSION ) {
        if ( reportProblems ) {
            Logger::reportMessage("MgfSceneBuildReader", Logger::ERROR, "MgfSceneBuildReader::read", LoggerFormat::format("'%s': unsupported scene build file version %d (this program reads version %d)", fileName, (int)version, (int)MgfSceneBuildFormat::VERSION));
        }
        return false;
    }
    return true;
}

bool
MgfSceneBuildReader::isBuildFile(const char *fileName) {
    if ( fileName == NULL || fileName[0] == '\0' ) {
        return false;
    }
    File file(fileName);
    if ( !(file.exists() && file.canRead() && file.isFile()) ) {
        return false;
    }
    FileInputStream fileInput(fileName);
    return readHeader(fileInput, fileName, false);
}

bool
MgfSceneBuildReader::read(const char *fileName, MgfSceneBuilder *builder) {
    if ( fileName == NULL || fileName[0] == '\0' || builder == NULL ) {
        return false;
    }
    File file(fileName);
    if ( !(file.exists() && file.canRead() && file.isFile()) ) {
        Logger::reportMessage("MgfSceneBuildReader", Logger::ERROR, "MgfSceneBuildReader::read", LoggerFormat::format("Can not read '%s'", fileName));
        return false;
    }
    FileInputStream fileInput(fileName);
    BufferedInputStream input(&fileInput);
    if ( !readHeader(input, fileName, true) ) {
        return false;
    }
    MgfSceneBuildReader reader(&input, fileName, builder);
    return reader.readCalls();
}

bool
MgfSceneBuildReader::fail(const char *problem) const {
    Logger::reportMessage("MgfSceneBuildReader", Logger::ERROR, "MgfSceneBuildReader::read", LoggerFormat::format("'%s', call %d: %s", fileName, numberOfCalls, problem));
    return false;
}

bool
MgfSceneBuildReader::readByte(int *value) {
    if ( FilePersistenceElement::readUnsignedInt8(*input, value) != PERSISTENCE_OK ) {
        return fail("the file ends inside a call");
    }
    return true;
}

bool
MgfSceneBuildReader::readFlag(bool *value) {
    int byte = 0;
    if ( !readByte(&byte) ) {
        return false;
    }
    if ( byte != 0 && byte != 1 ) {
        return fail("a flag is neither 0 nor 1");
    }
    *value = byte == 1;
    return true;
}

/**
Turboc port note: the int32 is read into a long (32 bits in this port's
FilePersistenceElement), then given as an int
*/
bool
MgfSceneBuildReader::readInt(int *value) {
    long readValue = 0;
    if ( FilePersistenceElement::readInt32LE(*input, &readValue) != PERSISTENCE_OK ) {
        return fail("the file ends inside a call");
    }
    *value = (int)readValue;
    return true;
}

bool
MgfSceneBuildReader::readDouble(double *value) {
    unsigned char bytes[8] = {0};
    if ( FilePersistenceElement::readBytesChecked(*input, bytes, 8) != PERSISTENCE_OK ) {
        return fail("the file ends inside a call");
    }
    *value = FilePersistenceElement::byteArray2doubleLE(bytes, 0);
    return true;
}

bool
MgfSceneBuildReader::readString(String *text) {
    int length = 0;
    if ( !readInt(&length) ) {
        return false;
    }
    if ( length < 0 || length > MgfSceneBuildFormat::MAXIMUM_STRING_BYTES ) {
        return fail("string length out of range");
    }
    char *characters = new char[length + 1];
    if ( FilePersistenceElement::readBytesChecked(*input, (unsigned char *)characters, length) != PERSISTENCE_OK ) {
        delete[] characters;
        return fail("the file ends inside a string");
    }
    characters[length] = '\0';
    *text = String(characters);
    delete[] characters;
    return true;
}

/**
Turboc port note: the non-diffuse color of the layout becomes the specular
color of the lobe
*/
bool
MgfSceneBuildReader::readLobe(MgfMaterialLobe **lobe) {
    *lobe = NULL;
    bool present = false;
    if ( !readFlag(&present) ) {
        return false;
    }
    if ( !present ) {
        return true;
    }
    double values[7];
    for ( int i = 0; i < 7; i++ ) {
        if ( !readDouble(&values[i]) ) {
            return false;
        }
    }
    *lobe = new MgfMaterialLobe(
        ColorRgb(values[0], values[1], values[2]),
        ColorRgb(values[3], values[4], values[5]),
        values[6]);
    return true;
}

bool
MgfSceneBuildReader::readMaterial() {
    String name;
    bool sided = false;
    MgfMaterialLobe *emission = NULL;
    MgfMaterialLobe *reflection = NULL;
    MgfMaterialLobe *transmission = NULL;
    double refractionIndexReal = 0.0;
    double refractionIndexImaginary = 0.0;
    const bool ok = readString(&name)
        && readFlag(&sided)
        && readLobe(&emission)
        && readLobe(&reflection)
        && readLobe(&transmission)
        && readDouble(&refractionIndexReal)
        && readDouble(&refractionIndexImaginary);
    // The definition adopts the lobes
    const MgfMaterialDefinition definition(
        name, emission, reflection, transmission,
        refractionIndexReal, refractionIndexImaginary, sided);
    if ( !ok ) {
        return false;
    }
    builder->defineMaterial(&definition);
    numberOfMaterials++;
    return true;
}

bool
MgfSceneBuildReader::readVertexIndex(int *vertexIndex) {
    if ( !readInt(vertexIndex) ) {
        return false;
    }
    if ( *vertexIndex < 0 || *vertexIndex >= numberOfVertices ) {
        return fail("vertex index out of range");
    }
    return true;
}

bool
MgfSceneBuildReader::readVertex() {
    double values[6];
    bool hasNormal = false;
    for ( int i = 0; i < 3; i++ ) {
        if ( !readDouble(&values[i]) ) {
            return false;
        }
    }
    if ( !readFlag(&hasNormal) ) {
        return false;
    }
    if ( hasNormal ) {
        for ( int i = 3; i < 6; i++ ) {
            if ( !readDouble(&values[i]) ) {
                return false;
            }
        }
    }
    const Vector3Dd point(values[0], values[1], values[2]);
    if ( hasNormal ) {
        const Vector3Dd normal(values[3], values[4], values[5]);
        builder->addVertex(point, &normal);
    } else {
        builder->addVertex(point, NULL);
    }
    numberOfVertices++;
    return true;
}

bool
MgfSceneBuildReader::readFace() {
    int numberOfFaceVertices = 0;
    if ( !readByte(&numberOfFaceVertices) ) {
        return false;
    }
    if ( numberOfFaceVertices != 3 && numberOfFaceVertices != 4 ) {
        return fail("a face has neither 3 nor 4 vertices");
    }
    int vertexHandles[4] = {-1, -1, -1, -1};
    for ( int i = 0; i < numberOfFaceVertices; i++ ) {
        if ( !readVertexIndex(&vertexHandles[i]) ) {
            return false;
        }
    }
    bool reversed = false;
    bool withBackFace = false;
    if ( !readFlag(&reversed) || !readFlag(&withBackFace) ) {
        return false;
    }
    builder->addFace(numberOfFaceVertices, vertexHandles, reversed, withBackFace);
    return true;
}

bool
MgfSceneBuildReader::readCall(int call) {
    switch ( call ) {
        case MgfSceneBuildFormat::CALL_BEGIN_SCENE:
            builder->beginScene();
            return true;
        case MgfSceneBuildFormat::CALL_DEFINE_MATERIAL:
            return readMaterial();
        case MgfSceneBuildFormat::CALL_SELECT_MATERIAL: {
            int materialHandle = 0;
            if ( !readInt(&materialHandle) ) {
                return false;
            }
            if ( materialHandle < -1 || materialHandle >= numberOfMaterials ) {
                return fail("material handle out of range");
            }
            builder->selectMaterial(materialHandle);
            return true;
        }
        case MgfSceneBuildFormat::CALL_BEGIN_SURFACE:
            builder->beginSurface();
            return true;
        case MgfSceneBuildFormat::CALL_END_SURFACE: {
            String objectName;
            if ( !readString(&objectName) ) {
                return false;
            }
            builder->endSurface(objectName);
            return true;
        }
        case MgfSceneBuildFormat::CALL_BEGIN_OBJECT:
            builder->beginObject();
            return true;
        case MgfSceneBuildFormat::CALL_END_OBJECT:
            builder->endObject();
            return true;
        case MgfSceneBuildFormat::CALL_ADD_VERTEX:
            return readVertex();
        case MgfSceneBuildFormat::CALL_ADD_BACK_VERTEX: {
            int vertexIndex = 0;
            if ( !readVertexIndex(&vertexIndex) ) {
                return false;
            }
            builder->addBackVertex(vertexIndex);
            return true;
        }
        case MgfSceneBuildFormat::CALL_ADD_FACE:
            return readFace();
        default:
            return fail("unknown call code");
    }
}

bool
MgfSceneBuildReader::readCalls() {
    while ( true ) {
        int call = 0;
        if ( FilePersistenceElement::readUnsignedInt8(*input, &call) != PERSISTENCE_OK ) {
            return fail("the file ends before the end of the scene");
        }
        numberOfCalls++;
        if ( call == MgfSceneBuildFormat::CALL_END_SCENE ) {
            builder->endScene();
            return true;
        }
        if ( !readCall(call) ) {
            return false;
        }
    }
}
