#include "vsdk/toolkit/scene/builder/SoftIdsWrapper.h"
#include "vsdk/toolkit/render/Softids.h"

SoftIdsWrapper::SoftIdsWrapper(const Scene *inScene, bool backfaceCulling, double epsilon):
    scene(*inScene),
    target(static_cast<int>(scene.camera->getViewportXSize()), static_cast<int>(scene.camera->getViewportYSize()), FaceIndexSample())
{
    SoftIds::renderVisibleFaces(scene, backfaceCulling, target, epsilon);
}
