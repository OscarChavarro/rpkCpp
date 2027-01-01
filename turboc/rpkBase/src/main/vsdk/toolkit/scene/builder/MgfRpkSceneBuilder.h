#ifndef __MGF_RPK_SCENE_BUILDER__
#define __MGF_RPK_SCENE_BUILDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"

/**
Builds RenderPark's scene model from the MGF reader: RpkVertex, Patch and
its back face twin, MeshSurface per surface and Compound per object. It owns
every geometry and material it creates. Materials are converted by its
MgfMaterialConverter, whose color space and monochrome option the application
sets before reading.
*/
class MgfRpkSceneBuilder : public MgfSceneBuilder {
  public:
    enum { MAXIMUM_GEOMETRY_STACK_DEPTH = 100 };

  private:
    double epsilon;
    MgfMaterialConverter materialConverter;

    // Materials defined, in definition order (handles), and the selected one:
    // null (no material) for the faces read before any material is selected
    ArrayList<PhongMaterial *> *materials;
    PhongMaterial *currentMaterial;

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
    Patch *newFace(RpkVertex *v1, RpkVertex *v2, RpkVertex *v3, RpkVertex *v4, BOOLEAN reversed);
    void disposeCurrentSurfaceLists();

  public:

    explicit MgfRpkSceneBuilder(double epsilon);
    ~MgfRpkSceneBuilder();

    MgfMaterialConverter &getMaterialConverter();

    // MgfSceneBuilder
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
