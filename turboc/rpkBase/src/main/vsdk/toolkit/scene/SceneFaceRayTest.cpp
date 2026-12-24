#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/scene/Scene.h"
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
    acceptFront((inHitFlags & FRONT) != 0),
    acceptBack((inHitFlags & BACK) != 0),
    exclusions(inExclusions),
    accepted()
{
}

SceneFaceRayTest::~SceneFaceRayTest() {
}

void
SceneFaceRayTest::storeHit(const int primitive, RpkRayHit *hitStore) const {
    scene.getFace(primitive)->recordHit(accepted, hitStore);
}

BOOLEAN
SceneFaceRayTest::accepts(const int face) const {
    const int primitive = preparedScene.getPrimitiveAt(face);
    return !exclusions.excludesFace(primitive) && !exclusions.excludesPatch(scene.getFace(primitive));
}

BOOLEAN
SceneFaceRayTest::testRange(const int first, const int count, const double minimumT, double &inOutBestT,
    const BOOLEAN anyHit, int &position)
{
    const int face = faces.rangeHit(first, count, ray->getOrigin(), ray->getDirection(), acceptFront, acceptBack,
        minimumT, inOutBestT, anyHit, *this, &accepted);
    if ( face < 0 ) {
        return FALSE;
    }
    position = face;
    return TRUE;
}
