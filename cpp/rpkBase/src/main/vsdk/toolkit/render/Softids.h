/**
Software ID rendering: because hardware ID rendering is tricky 
due to frame buffer formats, etc.
*/

#ifndef __SOFTIDS__
#define __SOFTIDS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/render/FaceVisibilityBuffer.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

class SoftIds {
  private:
    static void drawPatch(const Patch &patch, const Camera &camera,
                          const RendererConfiguration &renderOptions, FaceVisibilityBuffer &target, double epsilon);

  public:
    /** Renders into a cleared target with the camera's dimensions and full viewport. */
    static void renderVisibleFaces(const Scene &scene, const RendererConfiguration *renderOptions, FaceVisibilityBuffer &target, double epsilon);
    static unsigned long *softRenderIds(long *x, long *y, const Scene *scene, const RendererConfiguration *renderOptions, double epsilon);
    static void softRenderPixels(int width, int height, const ColorRgb *rgb, const ToneMappingContext &toneMapOptions);
};

#endif
