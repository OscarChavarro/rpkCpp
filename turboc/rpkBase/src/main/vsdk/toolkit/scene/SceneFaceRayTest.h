#ifndef __SCENE_FACE_RAY_TEST__
#define __SCENE_FACE_RAY_TEST__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/elements/RayExclusionSet.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRangeRayTest.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"

class Scene;

/**
RenderPark's exact face test as the range test of a VITRAL SceneRayQuery:
primitive i is face i of the scene's face table, with the
answer of Patch::intersect on the original ray, flags and exclusions, so an
index answer is decided by the same arithmetic as the voxel grid's, the
exclusions included (a face below an excluded geometry is rejected by its
face-index range, plan decision D5).

The faces are read from a PlanarFaceTable, in the order of
PreparedScene::getPrimitiveAt, not from their patches: the patch
is visited only by the few rays that cross its face, to look for it in the
exclusions, and the hit record is filled once, with the final hit, by
storeHit.

One object per query.

C++ port note: it is also the filter of the faces that are hit (`accepts`), a
lambda of testRange in the cpp port.
*/
class SceneFaceRayTest : public PrimitiveRangeRayTest, public PlanarFaceFilter {
  private:
    const Scene &scene;
    const PreparedScene &preparedScene;
    const PlanarFaceTable &faces;
    const Ray *ray;
    const BOOLEAN acceptFront;
    const BOOLEAN acceptBack;
    const RayExclusionSet &exclusions;
    PlanarFace::RayHit accepted;

  public:
    SceneFaceRayTest(
        const Scene &inScene,
        const PreparedScene &inPreparedScene,
        const PlanarFaceTable &inFaces,
        const Ray *inRay,
        int inHitFlags,
        const RayExclusionSet &inExclusions);
    virtual ~SceneFaceRayTest();

    /** See SceneRayQuery::closestHitInRanges */
    virtual BOOLEAN testRange(int first, int count, double minimumT, double &inOutBestT, BOOLEAN anyHit,
        int &position);

    /** True if the exclusions do not hold the face at this position of the table */
    virtual BOOLEAN accepts(int face) const;

    /** Fills in the hit record of the face the query answered */
    void storeHit(int primitive, RpkRayHit *hitStore) const;
};

#endif
