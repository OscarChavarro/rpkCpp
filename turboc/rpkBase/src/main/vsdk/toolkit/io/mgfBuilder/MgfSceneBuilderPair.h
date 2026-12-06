#ifndef __MGF_SCENE_BUILDER_PAIR__
#define __MGF_SCENE_BUILDER_PAIR__

#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilder.h"

/**
Gives every call to two scene builders, the primary one first. The results
are those of the primary builder, so the reader behaves as with the primary
builder alone. Used to build a scene and write its build file in one read.
Neither builder is owned.
*/
class MgfSceneBuilderPair : public MgfSceneBuilder {
  private:
    // Not copyable: declared, not defined
    MgfSceneBuilderPair(const MgfSceneBuilderPair &);
    MgfSceneBuilderPair &operator=(const MgfSceneBuilderPair &);

    MgfSceneBuilder *primary;
    MgfSceneBuilder *secondary;

  public:
    MgfSceneBuilderPair(MgfSceneBuilder *inPrimary, MgfSceneBuilder *inSecondary);
    ~MgfSceneBuilderPair();

    int defineMaterial(const MgfMaterialDefinition *definition);
    void selectMaterial(int materialHandle);
    void beginSurface();
    bool endSurface(const String &objectName);
    bool beginObject();
    int endObject();
    void beginScene();
    void endScene();
    int addVertex(const Vector3Dd &point, const Vector3Dd *normal);
    void addBackVertex(int vertexHandle);
    void addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace);
};

#endif
