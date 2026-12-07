#include "vsdk/toolkit/render/SoftIdsWrapper.h"
#include "vsdk/toolkit/render/Softids.h"

SoftIdsWrapper::SoftIdsWrapper(const Scene *inScene, const RendererConfiguration *renderOptions, double epsilon):
    scene(*inScene),
    target(static_cast<int>(scene.camera->getViewportXSize()), static_cast<int>(scene.camera->getViewportYSize()), FaceIndexSample())
{
    SoftIds::renderVisibleFaces(scene, renderOptions, target, epsilon);
}
