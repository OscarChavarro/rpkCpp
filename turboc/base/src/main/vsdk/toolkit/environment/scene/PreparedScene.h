#ifndef __PREPARED_SCENE__
#define __PREPARED_SCENE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.h"
#include "vsdk/toolkit/environment/scene/SceneIndexMethod.h"

class SpatialGroupTree;

/**
The geometric side of a scene, baked for ray queries (`SceneRayQuery`) and
independent of the raytracer that asks them: a flat table of primitives and
the spatial index over them.

A primitive is whatever the integrator tests at once: a body of a
`SimpleScene`, a traceable object of a POV scene, a RenderPark patch. Its row
has a type tag (chosen by the integrator), its bounds and the first of its
material indices. A material index is opaque: this class only hands it back,
and each integrator resolves it in its own table. The exact ray test of a
primitive belongs to the integrator too (`PrimitiveRayTest`), with its
arithmetic and tolerances.

The rows hold numbers only, with no pointers, so they can be copied as they
are to a buffer of a compute shader.

Filled with `addPrimitive` and closed with `buildIndex`; from then on it is
only read, by any number of threads. Primitives keep the order in which they
were added, which is the order of the BRUTE_FORCE index.
*/
class PreparedScene {
  private:
    ArrayList<double> bounds; // Six values per primitive
    ArrayList<char> bounded;
    ArrayList<int> types;
    ArrayList<int> firstMaterialIndices;
    SceneIndexMethod::Value indexMethod;
    /// OWN: deleted in `PreparedScene::buildGridIndex`, `PreparedScene::buildIndex`,
    /// `PreparedScene::~PreparedScene`.
    SpatialIndex* index; // Owned; null for BRUTE_FORCE, which needs none
    ArrayList<int> unboundedPrimitives; // Out of a VOXEL_GRID: tested first

    ArrayList<int> runEnds; // Of the run of primitives of one type that contains each position

    void collectUnboundedPrimitives();
    void collectRuns();

    // Not copyable: declared, not defined
    PreparedScene(const PreparedScene&);
    PreparedScene& operator=(const PreparedScene&);

  public:
    PreparedScene();
    ~PreparedScene();

    /**
    @param type tag of the integrator for the kind of primitive
    @param boxRef minimum x, y, z and maximum x, y, z of a box that contains
    every hit the exact test may accept, or null when it is not bounded
    @param firstMaterialIndex material index of the primitive, or the first
    one when it has several
    @return the index of the primitive
    */
    /// BORROW: `boxRef`: valid during the call; never deleted here.
    int addPrimitive(int type, const double* boxRef, int firstMaterialIndex);

    /** Builds the index that prunes the queries; call it once, at the end */
    void buildIndex(SceneIndexMethod::Value method);

    /**
    Builds a VOXEL_GRID that follows the groups of a scene hierarchy. The tree
    has its own boxes of the primitives, with the same indices; the primitives
    that are not in it are not found.
    */
    void buildGridIndex(const SpatialGroupTree& groups);

    int getNumberOfPrimitives() const { return (int)types.size(); }
    int getType(int primitive) const { return types.get(primitive); }
    int getFirstMaterialIndex(int primitive) const { return firstMaterialIndices.get(primitive); }
    BOOLEAN isBounded(int primitive) const { return bounded.get(primitive) != 0; }
    /** @return the six values of the box; zeros when it is not bounded */
    /// BORROW (return): address of `get`; never deleted by the caller.
    const double* getBounds(int primitive) const { return &bounds.get(6L * primitive); }
    SceneIndexMethod::Value getIndexMethod() const { return indexMethod; }
    /// BORROW (return): attribute `index`; never deleted by the caller.
    const SpatialIndex* getIndex() const { return index; }
    /**
    The order in which the primitives lie in the ranges of
    `SceneRayQuery::closestHitInRanges`: that of the leaves of the hierarchy,
    then the unbounded ones; without a hierarchy, the order of the scene.
    Tables that are read by ranges are filled in this order.
    */
    int getPrimitiveAt(int position) const;
    /**
    @return the end of the run of consecutive positions, of primitives of the
    same type, that contains this one: a range test switches on the type once
    per run
    */
    int getRunEnd(int position) const { return runEnds.get(position); }
    const ArrayList<int>& getUnboundedPrimitives() const { return unboundedPrimitives; }
    /** @return the size its `SpatialIndexWorkspace` needs */
    int getWorkspaceSize() const { return index != 0 ? index->getWorkspaceSize() : 0; }
};

#endif
