/**
Iterates over all pixels of the screen calling
a callback function. This function should return the color for
that pixel. This color is transformed into RGB and displayed.
Several functions are provided for different iterating schemes
*/

#ifndef __SCREEN_ITERATE__
#define __SCREEN_ITERATE__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/scene/RpkBackground.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterateState.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class ScreenPixelCallback {
  public:
    virtual ~ScreenPixelCallback();
    virtual ColorRgb call(const CameraRaySampler *camera, const SceneQuery *query, SceneQueryWorkspace *workspace,
                          RpkBackground *background, int x, int y) const = 0;
};

inline
ScreenPixelCallback::~ScreenPixelCallback() {
}

class ScreenIterate {
  private:
    static ScreenIterateState state;

    static unsigned char wakeUpRender();
    static void init();
    static void finish();
    static void updateCpuSecs();
    static void
    fillRect(
        const CameraRaySampler *camera,
        int x0,
        int y0,
        int x1,
        int y1,
        ColorRgb col,
        ColorRgb *rgb);

  public:
    static void
    sequential(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        const ScreenPixelCallback &callback,
        const ToneMappingContext &toneMapOptions);

    static void
    progressive(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        const ScreenPixelCallback &callback,
        const ToneMappingContext &toneMapOptions);
};

#endif
