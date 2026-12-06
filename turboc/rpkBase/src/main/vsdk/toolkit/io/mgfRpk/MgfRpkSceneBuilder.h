#ifndef __MGF_RPK_SCENE_BUILDER__
#define __MGF_RPK_SCENE_BUILDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilder.h"
#include "vsdk/toolkit/material/RpkMaterial.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"

/**
Builds RenderPark's scene model from the MGF reader: RpkVertex, Patch and
its back face twin, MeshSurface per surface and Compound per object. It owns
every geometry and material it creates. It builds the same scene from the
calls of a scene build file (io/bin) as from the MGF reader.
*/
class MgfRpkSceneBuilder : public MgfSceneBuilder {
  public:
    enum { MAXIMUM_GEOMETRY_STACK_DEPTH = 100 };

  private:
    RpkMaterial *initialMaterial;
    double epsilon;

    // Materials defined, in definition order (handles), and the selected one
    ArrayList<RpkMaterial *> *materials;
    RpkMaterial *currentMaterial;

    // Vertex handles: every front vertex created, in creation order
    ArrayList<RpkVertex *> *vertices;

    // Lists of the open surface: they go to its MeshSurface
    ArrayList<Vector3Dd *> *currentPointList;
    ArrayList<Vector3Dd *> *currentNormalList;
    ArrayList<RpkVertex *> *currentVertexList;
    ArrayList<Patch *> *currentFaceList;

    // Geometry lists of the open objects
    int geometryStackHeadIndex;
    ArrayList<RpkGeometry *> *geometryStack[MAXIMUM_GEOMETRY_STACK_DEPTH];
    ArrayList<RpkGeometry *> *currentGeometryList;

    // Every geometry created, for deletion
    ArrayList<RpkGeometry *> *allGeometries;

    // Scene output
    ArrayList<RpkGeometry *> *geometries;

    Vector3Dd *installPoint(const Vector3Dd &point);
    Vector3Dd *installNormal(double x, double y, double z);
    RpkVertex *installVertex(Vector3Dd *point, Vector3Dd *normal);
    RpkVertex *backVertexOf(int vertexHandle) const;
    Patch *newFace(RpkVertex *v1, RpkVertex *v2, RpkVertex *v3, RpkVertex *v4, bool reversed);
    void disposeCurrentSurfaceLists();

  public:

    // initialMaterial (not owned) is the material of the faces read before
    // any material is selected
    MgfRpkSceneBuilder(RpkMaterial *initialMaterial, double epsilon);
    ~MgfRpkSceneBuilder();

    // MgfSceneBuilder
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

    // Top-level geometries of the scene, null before endScene
    ArrayList<RpkGeometry *> *getGeometries() const;

    // Drops the mesh surfaces without vertices from the list and frees them
    void removeEmptyMeshSurfaces(ArrayList<RpkGeometry *> *geometryList);

    // Prints the geometry counts and frees every geometry and material
    void freeModel();
};

inline ArrayList<RpkGeometry *> *
MgfRpkSceneBuilder::getGeometries() const {
    return geometries;
}

#endif
