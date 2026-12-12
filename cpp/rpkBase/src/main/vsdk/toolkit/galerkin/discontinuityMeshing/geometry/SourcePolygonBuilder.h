#ifndef __SOURCE_POLYGON_BUILDER__
#define __SOURCE_POLYGON_BUILDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

/**
Merges the patches that have a source level into source polygons
(doc/discontinuityMeshing.md, "Sources"): patches of the same level and
material, coplanar, and connected through shared edges form one polygon.
Its boundary is found by cancelling the edges that two members share in
opposite directions and chaining the rest into loops; the collinear
vertices are removed. When the edges do not chain (a non-conforming
mesh), every member becomes a polygon of its own. Works in patch order, so
the result does not depend on the threads. Stateless.
*/
class SourcePolygonBuilder {
  private:
    static constexpr double RELATIVE_TOLERANCE = 1.0e-6;
    static constexpr double COLLINEAR_SINE = 1.0e-9;

    static double toleranceOf(const PatchMesh *a, const PatchMesh *b);
    static bool samePoint(const Vector3Dd &a, const Vector3Dd &b, double tolerance);
    static bool mergeable(const PatchMesh *a, const PatchMesh *b);
    static int findRoot(java::ArrayList<int> *parent, int i);
    static bool buildBoundary(
        const java::ArrayList<PatchMesh *> &members,
        java::ArrayList<Vector3Dd> *vertices,
        java::ArrayList<int> *loopStarts);
    static void addPolygon(
        const java::ArrayList<PatchMesh *> &members,
        int level,
        java::ArrayList<SourcePolygon *> *sources);

  public:
    /**
    Builds the source polygons of levels 1 to maximumLevel from the source
    level of every mesh, and gives every member mesh the index of its polygon
    */
    static void build(
        const java::ArrayList<PatchMesh *> *meshes,
        int maximumLevel,
        java::ArrayList<SourcePolygon *> *sources);
};

#endif
