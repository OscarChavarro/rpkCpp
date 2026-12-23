/**
Surfaces are basically a list of patches representing a simple object with given material
*/

#ifndef __MESH_SURFACE__
#define __MESH_SURFACE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/MaterialColorFlags.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"

class MeshSurface final : public RpkGeometry {
  private:
    static int nextSurfaceId;

    static void normalizeVertexColor(RpkVertex *vertex);

  public:
    int meshId;
    char *objectName;

    static MaterialColorFlags colorFlags;

    /**
    The vertices of the patches. Each vertex contains a pointer to the vertex
    coordinates and normal vector at the vertex, which are in the MeshSurface 'positions'
    and 'normals' list. Different vertices can share the same coordinates and/or
    normals
    */
    java::ArrayList<RpkVertex *> *vertices;

    // A list of positions at the vertices of the patches of the surface
    java::ArrayList<Vector3Dd *> *positions;

    // A list of normals at the vertices of the patches
    java::ArrayList<Vector3Dd *> *normals;

    /**
    The patches making up the MeshSurface. Each patch contains pointers to three
    or four vertices in the 'vertices' list of the MeshSurface. Different patches
    can share the same Vertex. Each vertex also contains a list of pointers to
    the patches that share the vertex. This can be used for e.g. Gouraud shading
    if a color is assigned to each vertex. Each patch also contains a back pointer to
    to MeshSurface to which it belongs
    */
    java::ArrayList<Patch *> *faces;

    PhongMaterial *material;

    MeshSurface(
        char *inObjectName,
        PhongMaterial *inMaterial,
        java::ArrayList<Vector3Dd *> *inPoints,
        java::ArrayList<Vector3Dd *> *inNormals,
        java::ArrayList<RpkVertex *> *inVertices,
        java::ArrayList<Patch *> *inFaces,
        MaterialColorFlags inFlags,
        double epsilon);
    ~MeshSurface() final;

    RpkRayHit *
    discretizationIntersect(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        double epsilon) const final;
};

#endif
