#ifndef __MGF_SCENE_BUILD_READER__
#define __MGF_SCENE_BUILD_READER__

#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilder.h"

/**
Reads a scene build file (MgfSceneBuildFormat) and makes its calls, in
order, on a scene builder: the builder builds the same scene as from the MGF
file the build file was written from. The calls are checked before they are
made (known codes, vertex and material handles already created, 3 or 4
vertices per face), so a damaged file stops the reading with a message
instead of reaching the builder.
*/
class MgfSceneBuildReader {
  private:
    java::InputStream *input;
    const char *fileName;
    MgfSceneBuilder *builder;
    int numberOfMaterials;
    int numberOfVertices;
    int numberOfCalls;

    MgfSceneBuildReader(java::InputStream *inInput, const char *inFileName, MgfSceneBuilder *inBuilder);

    bool readCalls();
    bool readCall(int call);
    bool readByte(int *value);
    bool readFlag(bool *value);
    bool readInt(int *value);
    bool readDouble(double *value);
    bool readString(java::String *text);
    bool readLobe(PhongLobe **lobe);
    bool readVertexIndex(int *vertexIndex);
    bool readMaterial();
    bool readVertex();
    bool readFace();
    bool fail(const char *problem) const;
    static bool readHeader(java::InputStream &input, const char *fileName, bool reportProblems);

  public:
    // True when the file starts with the header of a build file
    static bool isBuildFile(const char *fileName);

    // False, with a message, when the file can not be read or is not a
    // valid build file; the builder may then hold part of the scene
    static bool read(const char *fileName, MgfSceneBuilder *builder);
};

#endif
