#ifndef __SOURCE_POLYGON_BUILDER__
#define __SOURCE_POLYGON_BUILDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

/**
Merges the patches that have a source level into source polygons
(doc/discontinuityMeshing.md, "Sources"): patches of the same level and
material, coplanar, and connected through shared edges form one polygon.
Its boundary is found by cancelling the edges that two members share in
opposite directions and chaining the rest into loops; the collinear
vertices are removed. When the edges do not chain (a non-conforming
mesh), every member becomes a polygon of its own. Works in patch order, so
the result does not depend on the threads.

Luminaires (decision 15): the emitters (level 1) of one material that
touch each other, through a shared vertex, form a luminaire. A luminaire
made of more than MAXIMUM_POLYGONS_PER_LUMINAIRE source polygons is a
tessellated curved emitter (a sphere, a cylinder): the edges of its facets
are not discontinuities of the true source, and locating the events of its
hundreds of facets would multiply the location work by their number. Its
patches get no source polygon: they cast no discontinuities and their links
are classified by shadow rays. Stateless.
*/
class SourcePolygonBuilder {
  private:
    static const double RELATIVE_TOLERANCE;
    static const double COLLINEAR_SINE;
    static const int MAXIMUM_POLYGONS_PER_LUMINAIRE = 12;

    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static double toleranceOf(const PatchMesh *aRef, const PatchMesh *bRef);
    static BOOLEAN samePoint(const Vector3Dd &a, const Vector3Dd &b, double tolerance);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN mergeable(const PatchMesh *aRef, const PatchMesh *bRef);
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN touching(const PatchMesh *aRef, const PatchMesh *bRef);
    /// BORROW: `parentRef`: valid during the call; never deleted here.
    static int findRoot(ArrayList<int> *parentRef, int i);
    /// BORROW: `verticesRef`, `loopStartsRef`: valid during the call; never deleted here.
    static BOOLEAN buildBoundary(
        const ArrayList<PatchMesh *> &members,
        ArrayList<Vector3Dd> *verticesRef,
        ArrayList<int> *loopStartsRef);
    /// BORROW: `sourcesRef`: valid during the call; never deleted here.
    static void addPolygon(
        const ArrayList<PatchMesh *> &members,
        int level,
        ArrayList<SourcePolygon *> *sourcesRef);

  public:
    /**
    Builds the source polygons of levels 1 to maximumLevel from the source
    level of every mesh, and gives every member mesh the index of its polygon
    */
    /// BORROW: `meshesRef`, `sourcesRef`: valid during the call; never deleted here.
    static void build(
        const ArrayList<PatchMesh *> *meshesRef,
        int maximumLevel,
        ArrayList<SourcePolygon *> *sourcesRef);
};

#endif
