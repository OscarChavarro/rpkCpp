#ifndef __MGF_SCENE_BUILDER__
#define __MGF_SCENE_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfWarningReporter.h"

/**
Receiver of the scene that the MGF reader parses. The reader keeps the MGF
syntax, its contexts and transforms, and decides every vertex, face, surface
and object; a builder turns those decisions into a scene model. The calls come
in the order of the MGF input, and a builder that numbers what it creates
must keep that order.

Vertices are named by the handle that addVertex returns: its position in
creation order, from 0, as for materials, so that the calls recorded for
one builder can be given to another. A vertex may be used by faces of later
surfaces. A face is given by the handles of its vertices,
already split by the reader into triangles and convex quadrilaterals.
*/
class MgfSceneBuilder {
  public:
    // Results of endObject
    enum { OBJECT_CLOSED_WITH_GEOMETRY = 0 };
    enum { OBJECT_CLOSED_EMPTY = 1 };
    enum { OBJECT_STACK_UNDERFLOW = 2 };

    virtual ~MgfSceneBuilder();

    // Materials: the handle of a definition is its position in definition
    // order, from 0; handle -1 is the builder's initial material, used until
    // the first selection. The builder copies what it keeps of the definition,
    // and reports what it finds wrong in it to warnings (the reader's, at the
    // position of the face that uses the material)
    /// BORROW: `definitionRef`, `warningsRef`: valid during the call; never deleted here.
    virtual int defineMaterial(const MgfMaterialDefinition *definitionRef, MgfWarningReporter *warningsRef) = 0;
    virtual void selectMaterial(int materialHandle) = 0;

    // A surface is a run of faces with one material
    virtual void beginSurface() = 0;
    // Returns true when the surface had faces and was kept; objectName is
    // empty when there is none
    virtual BOOLEAN endSurface(const String &objectName) = 0;

    // Objects ('o' scopes) group the surfaces and objects they contain.
    // beginObject returns false when objects are nested too deep
    virtual BOOLEAN beginObject() = 0;
    virtual int endObject() = 0;

    // Start of the input: an empty top level
    virtual void beginScene() = 0;
    // End of the input: what is open at the top level becomes the scene
    virtual void endScene() = 0;

    // A vertex at a transformed point, with an optional transformed normal
    /// BORROW: `normalRef`: valid during the call; never deleted here.
    virtual int addVertex(const Vector3Dd &point, const Vector3Dd *normalRef) = 0;
    // The back face twin of a vertex, for two-sided materials: created once
    // per vertex, at the first call
    virtual void addBackVertex(int vertexHandle) = 0;
    // A triangle or a quadrilateral; reversed when the current transform
    // mirrors. withBackFace adds the twin face over the back vertices
    /// BORROW: `vertexHandlesRef`: valid during the call; never deleted here.
    virtual void addFace(int numberOfVertices, const int *vertexHandlesRef, BOOLEAN reversed, BOOLEAN withBackFace) = 0;
};

inline
MgfSceneBuilder::~MgfSceneBuilder() {
}

#endif
