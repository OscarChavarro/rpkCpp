#ifndef __SCENE_FACE_RAY_TEST__
#define __SCENE_FACE_RAY_TEST__

#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RayExclusionSet.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"
#include "vsdk/toolkit/scene/Scene.h"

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
*/
class SceneFaceRayTest final {
  private:
    const Scene &scene;
    const PreparedScene &preparedScene;
    const PlanarFaceTable &faces;
    const Ray *ray;
    const bool acceptFront;
    const bool acceptBack;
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

    /** See SceneRayQuery::closestHitInRanges */
    bool testRange(int first, int count, double minimumT, double &inOutBestT, bool anyHit, int &position);

    /** Fills in the hit record of the face the query answered */
    void storeHit(int primitive, RpkRayHit *hitStore) const;
};

// Inline, so the index queries templated on this class have the face tests in
// their leaf loop
inline bool
SceneFaceRayTest::testRange(const int first, const int count, const double minimumT, double &inOutBestT,
    const bool anyHit, int &position)
{
    const auto isIncluded = [this](const int face) {
        const int primitive = preparedScene.getPrimitiveAt(face);
        return !exclusions.excludesFace(primitive) && !exclusions.excludesPatch(scene.getFace(primitive));
    };
    const int face = faces.rangeHit(first, count, ray->getOrigin(), ray->getDirection(), acceptFront, acceptBack,
        minimumT, inOutBestT, anyHit, isIncluded, &accepted);
    if ( face < 0 ) {
        return false;
    }
    position = face;
    return true;
}

#endif
