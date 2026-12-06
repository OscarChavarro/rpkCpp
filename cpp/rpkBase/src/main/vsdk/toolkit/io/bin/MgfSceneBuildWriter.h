#ifndef __MGF_SCENE_BUILD_WRITER__
#define __MGF_SCENE_BUILD_WRITER__

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilder.h"

/**
A scene builder that builds the scene build file (MgfSceneBuildFormat) of
the calls it receives, in memory; save writes it. Its results follow the
MgfSceneBuilder contract for a builder without a nesting limit, so it can
also be the only builder of a reader.
*/
class MgfSceneBuildWriter final : public MgfSceneBuilder {
  private:
    java::ByteArrayOutputStream bytes;
    int numberOfMaterials;
    int numberOfVertices;

    // For the results: faces of the open surface, and geometries kept at each
    // open object level (the top level first)
    int facesInSurface;
    java::ArrayList<int> geometriesPerLevel;

    void writeCall(int call);
    void writeFlag(bool value);
    void writeDouble(double value);
    void writeString(const java::String &text);
    void writeLobe(const PhongLobe *lobe);

    // Not copyable: declared, not defined
    MgfSceneBuildWriter(const MgfSceneBuildWriter &);
    MgfSceneBuildWriter &operator=(const MgfSceneBuildWriter &);

  public:
    MgfSceneBuildWriter();
    ~MgfSceneBuildWriter() override;

    // Writes the file; false, with a message, when it can not
    bool save(const char *fileName) const;

    int defineMaterial(const MgfMaterialDefinition *definition) override;
    void selectMaterial(int materialHandle) override;
    void beginSurface() override;
    bool endSurface(const java::String &objectName) override;
    bool beginObject() override;
    int endObject() override;
    void beginScene() override;
    void endScene() override;
    int addVertex(const Vector3Dd &point, const Vector3Dd *normal) override;
    void addBackVertex(int vertexHandle) override;
    void addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) override;
};

#endif
