#ifndef __MGF_TRACE_SCENE_BUILDER__
#define __MGF_TRACE_SCENE_BUILDER__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
Scene builder that writes every call the MGF reader makes, with its arguments
and result, one line per call, and passes the call on to another builder,
whose results it returns. Doubles are written in hexadecimal (C's %a, as
glibc writes it), so two traces are equal only when every value is equal to
the bit. It is the gate of doc/mgfPlan.md: a refactor of the reader must keep
the trace of every scene.
A material is written twice: the MGF record the reader gives ("materialRecord")
and its lobes by an MgfMaterialConverter, the default one unless changed
through getConverter ("defineMaterial").

Turbo C++ port note: Turbo C++ 3.0's printf has no %a, so writeHexadecimal
writes it from the bits of the double (the same text as glibc's %a).
*/
class MgfTraceSceneBuilder : public MgfSceneBuilder {
  private:
    MgfSceneBuilder *target;
    FILE *output;
    MgfMaterialConverter converter;

    void writeHexadecimal(double value);
    void writeLobe(const char *label, const PhongLobe *lobe);
    void writeComponent(const char *label, const MgfMaterialComponent &component);
    void writeRecord(const MgfMaterialDefinition *definition);

    // Not copyable: declared, not defined
    MgfTraceSceneBuilder(const MgfTraceSceneBuilder &);
    MgfTraceSceneBuilder &operator=(const MgfTraceSceneBuilder &);

  public:
    MgfTraceSceneBuilder(MgfSceneBuilder *inTarget, FILE *inOutput);
    MgfMaterialConverter &getConverter();

    int defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings);
    void selectMaterial(int materialHandle);
    void beginSurface();
    BOOLEAN endSurface(const String &objectName);
    BOOLEAN beginObject();
    int endObject();
    void beginScene();
    void endScene();
    int addVertex(const Vector3Dd &point, const Vector3Dd *normal);
    void addBackVertex(int vertexHandle);
    void addFace(int numberOfVertices, const int *vertexHandles, BOOLEAN reversed, BOOLEAN withBackFace);
};

#endif
