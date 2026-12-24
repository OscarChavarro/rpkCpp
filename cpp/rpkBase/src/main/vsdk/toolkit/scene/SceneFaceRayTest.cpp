#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/scene/SceneFaceRayTest.h"

SceneFaceRayTest::SceneFaceRayTest(
    const Scene &inScene,
    const PreparedScene &inPreparedScene,
    const PlanarFaceTable &inFaces,
    const Ray *inRay,
    const int inHitFlags,
    const RayExclusionSet &inExclusions):
    scene(inScene),
    preparedScene(inPreparedScene),
    faces(inFaces),
    ray(inRay),
    acceptFront((inHitFlags & RayHitFlag::FRONT) != 0),
    acceptBack((inHitFlags & RayHitFlag::BACK) != 0),
    exclusions(inExclusions),
    accepted()
{
}

void
SceneFaceRayTest::storeHit(const int primitive, RpkRayHit *hitStore) const {
    scene.getFace(primitive)->recordHit(accepted, hitStore);
}
