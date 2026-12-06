#ifndef __MGF_SCENE_BUILDER_PAIR__
#define __MGF_SCENE_BUILDER_PAIR__

#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilder.h"

/**
Gives every call to two scene builders, the primary one first. The results
are those of the primary builder, so the reader behaves as with the primary
builder alone. Used to build a scene and write its build file in one read.
Neither builder is owned.
*/
class MgfSceneBuilderPair final : public MgfSceneBuilder {
  private:
    MgfSceneBuilder *primary;
    MgfSceneBuilder *secondary;

    // Not copyable: declared, not defined
    MgfSceneBuilderPair(const MgfSceneBuilderPair &);
    MgfSceneBuilderPair &operator=(const MgfSceneBuilderPair &);

  public:
    MgfSceneBuilderPair(MgfSceneBuilder *inPrimary, MgfSceneBuilder *inSecondary);
    ~MgfSceneBuilderPair() override;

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
