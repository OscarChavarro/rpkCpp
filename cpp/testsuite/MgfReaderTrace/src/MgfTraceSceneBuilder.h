#ifndef __MGF_TRACE_SCENE_BUILDER__
#define __MGF_TRACE_SCENE_BUILDER__

#include <cstdio>

#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
Scene builder that writes every call the MGF reader makes, with its arguments
and result, one line per call, and passes the call on to another builder,
whose results it returns. Doubles are written in hexadecimal (%a), so two
traces are equal only when every value is equal to the bit. It is the gate of
doc/mgfPlan.md: a refactor of the reader must keep the trace of every scene.
A material is written twice: the MGF record the reader gives ("materialRecord")
and its lobes by an MgfMaterialConverter, the default one unless changed
through getConverter ("defineMaterial").
*/
class MgfTraceSceneBuilder final : public MgfSceneBuilder {
  private:
    MgfSceneBuilder *target;
    FILE *output;
    MgfMaterialConverter converter;

    void writeLobe(const char *label, const PhongLobe *lobe);
    void writeComponent(const char *label, const MgfMaterialComponent &component);
    void writeRecord(const MgfMaterialDefinition *definition);

    // Not copyable: declared, not defined
    MgfTraceSceneBuilder(const MgfTraceSceneBuilder &);
    MgfTraceSceneBuilder &operator=(const MgfTraceSceneBuilder &);

  public:
    MgfTraceSceneBuilder(MgfSceneBuilder *inTarget, FILE *inOutput);
    MgfMaterialConverter &getConverter();

    int defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings) override;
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
